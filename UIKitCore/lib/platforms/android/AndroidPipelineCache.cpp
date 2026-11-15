#include "AndroidPipelineCache.hpp"
#include "AndroidCacheFormat.hpp"
#include "AndroidShaderABI.hpp"
#include <SDL3/SDL_system.h>
#include "include/core/SkData.h"
#include "include/gpu/graphite/Context.h"
#include "include/gpu/graphite/ContextOptions.h"
#include "include/gpu/graphite/PrecompileContext.h"
#include "include/gpu/graphite/precompile/PaintOptions.h"
#include "include/gpu/graphite/precompile/Precompile.h"
#include "include/gpu/graphite/precompile/PrecompileShader.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <unistd.h>

namespace NXKit::Internal {
// Optional application-specific seeds, generated without a component-kit dependency.
struct AndroidPipelineSeed { const char* name; const unsigned char* data; size_t size; };
extern const AndroidPipelineSeed androidPipelineSeeds[];
extern const size_t androidPipelineSeedCount;
namespace {
using namespace AndroidCacheFormat;
using Clock = std::chrono::steady_clock;
constexpr std::string_view abi = NXKIT_ANDROID_SHADER_ABI;
bool enabled(const char* name) {
    const auto* value = std::getenv(name);
    return value && std::string_view(value) == "1";
}
std::vector<uint8_t> readFile(const std::string& path) {
    auto* file = std::fopen(path.c_str(), "rb");
    if (!file) return {};
    std::vector<uint8_t> bytes;
    if (std::fseek(file, 0, SEEK_END) == 0) {
        const auto length = std::ftell(file);
        if (length > 0 && size_t(length) <= maximumSize + headerSize && std::fseek(file, 0, SEEK_SET) == 0) {
            bytes.resize(size_t(length));
            if (std::fread(bytes.data(), 1, bytes.size(), file) != bytes.size()) bytes.clear();
        }
    }
    std::fclose(file);
    return bytes;
}
bool writeFile(const std::string& path, std::span<const uint8_t> bytes) {
    if (path.empty() || bytes.empty()) return false;
    auto* file = std::fopen((path + ".tmp").c_str(), "wb");
    if (!file) return false;
    bool success = std::fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();
    if (std::fflush(file) != 0 || ::fsync(::fileno(file)) != 0) success = false;
    if (std::fclose(file) != 0) success = false;
    if (success) success = std::rename((path + ".tmp").c_str(), path.c_str()) == 0;
    if (!success) std::remove((path + ".tmp").c_str());
    return success;
}
std::vector<uint8_t> seed(std::string_view name, std::string_view magic) {
    for (size_t i = 0; i < androidPipelineSeedCount; ++i) {
        const auto& item = androidPipelineSeeds[i];
        if (item.name == name) {
            const auto payload = decode({item.data, item.size}, magic, abi);
            return {payload.begin(), payload.end()};
        }
    }
    return {};
}
}

struct AndroidPipelineCache::State {
    VkPhysicalDeviceProperties properties;
    PipelineObserver pipelineObserver = nullptr;
    std::string directory;
    std::vector<RuntimeEffectSource> catalog;
    std::vector<sk_sp<SkRuntimeEffect>> effects;
    std::vector<sk_sp<SkData>> keys;
    size_t keyBytes = 0;
    std::mutex mutex;
    Clock::time_point changed = Clock::now();
    bool dirty = true, bundledOnly = enabled("NXKIT_ANDROID_BUNDLED_CACHE_ONLY");
    bool nativeInstalled = false;
    sk_sp<SkData> loadedNative;
    std::atomic_size_t runtimePipelines = 0, precompiledPipelines = 0, hits = 0, unkeyed = 0;
    std::vector<uint8_t> payload(const char* name, std::string_view magic) {
        if (!bundledOnly && !directory.empty()) {
            const auto bytes = readFile(directory + "/" + name);
            const auto data = decode(bytes, magic, abi);
            if (!data.empty()) return {data.begin(), data.end()};
        }
        return seed(name, magic);
    }
    void remember(sk_sp<SkData> data) {
        if (!data || !data->size() || data->size() > 1024 * 1024) return;
        std::lock_guard lock(mutex);
        for (const auto& key : keys)
            if (key->equals(data.get())) return;
        if (keys.size() >= 4096 || keyBytes + data->size() > 4 * 1024 * 1024) return;
        keyBytes += data->size(); keys.push_back(std::move(data));
        dirty = true; changed = Clock::now();
    }
};

AndroidPipelineCache::AndroidPipelineCache(const VkPhysicalDeviceProperties& properties, PipelineObserver observer)
    : state(std::make_unique<State>()) {
    auto& s = *state;
    s.properties = properties;
    s.pipelineObserver = observer;
    if (const auto base = SDL_GetAndroidCachePath()) {
        s.directory = std::string(base) + "/NXKit/Vulkan/" + std::string(abi);
        std::error_code error;
        std::filesystem::create_directories(s.directory, error);
        if (error) s.directory.clear();
    }
    if (s.directory.empty()) SkDebugf("Android shader cache directory unavailable; using memory/bundled data only.\n");
    const auto bytes = s.payload("runtime.effects", catalogMagic);
    if (!decodeSources(bytes, s.catalog)) s.catalog.clear();
    for (const auto& source : s.catalog) {
        auto result = source.blender ? SkRuntimeEffect::MakeForBlender(SkString(source.source))
                                    : SkRuntimeEffect::MakeForShader(SkString(source.source));
        if (!result.effect) { s.effects.clear(); s.catalog.clear(); break; }
        s.effects.push_back(std::move(result.effect));
    }
    installRuntimeEffectSources(s.catalog, s.effects);
    SkDebugf("Android shader ABI %s; restored %zu runtime effects.\n", NXKIT_ANDROID_SHADER_ABI, s.effects.size());
}
AndroidPipelineCache::~AndroidPipelineCache() = default;

void AndroidPipelineCache::configure(skgpu::graphite::ContextOptions& options) {
    options.fPersistentPipelineStorage = this;
    options.fUserDefinedKnownRuntimeEffects = {state->effects.data(), state->effects.size()};
    options.fPipelineCallbackContext = state.get();
    options.fPipelineCachingCallback = [](void* pointer,
            skgpu::graphite::ContextOptions::PipelineCacheOp operation, const std::string& label,
            uint32_t, bool precompiled, sk_sp<SkData> data) {
        auto& s = *static_cast<State*>(pointer);
        if (operation == skgpu::graphite::ContextOptions::PipelineCacheOp::kPipelineFound) { ++s.hits; return; }
        if (s.pipelineObserver) s.pipelineObserver(label);
        if (precompiled) ++s.precompiledPipelines; else ++s.runtimePipelines;
        if (!data) ++s.unkeyed;
        s.remember(std::move(data));
        std::lock_guard lock(s.mutex);
        s.dirty = true; s.changed = Clock::now();
    };
}
sk_sp<SkData> AndroidPipelineCache::load() {
    auto& s = *state;
    std::array<uint8_t, 16> uuid;
    std::copy_n(s.properties.pipelineCacheUUID, uuid.size(), uuid.begin());
    const auto compatible = [&](const auto& bytes) {
        return compatibleNative(bytes, s.properties.vendorID, s.properties.deviceID, s.properties.driverVersion, uuid);
    };
    std::vector<uint8_t> bytes;
    if (!s.bundledOnly && !s.directory.empty()) {
        const auto disk = readFile(s.directory + "/pipeline.cache");
        const auto payload = decode(disk, nativeMagic, abi);
        bytes.assign(payload.begin(), payload.end());
        s.nativeInstalled = compatible(bytes);
    }
    if (!s.nativeInstalled) bytes = seed("pipeline.cache", nativeMagic);
    if (!compatibleNative(bytes, s.properties.vendorID, s.properties.deviceID, s.properties.driverVersion, uuid)) {
        SkDebugf("Android Vulkan native cache empty/incompatible; rebuilding on this GPU.\n");
        return nullptr;
    }
    SkDebugf("Android Vulkan loaded %zu native cache bytes (%s).\n", bytes.size() - 8,
             s.nativeInstalled ? "disk" : "bundled");
    s.loadedNative = SkData::MakeWithCopy(bytes.data() + 8, bytes.size() - 8);
    return s.loadedNative;
}
void AndroidPipelineCache::store(const SkData& data) {
    auto& s = *state;
    if (s.directory.empty() || data.size() > maximumSize - 8) return;
    std::vector<uint8_t> payload;
    append64(payload, s.properties.driverVersion);
    const auto bytes = std::span(static_cast<const uint8_t*>(data.data()), data.size());
    payload.insert(payload.end(), bytes.begin(), bytes.end());
    if (writeFile(s.directory + "/pipeline.cache", encode(payload, nativeMagic, abi))) {
        s.nativeInstalled = true;
        SkDebugf("Android Vulkan saved %zu native cache bytes.\n", data.size());
    } else SkDebugf("Android Vulkan cache write failed; retaining runtime fallback.\n");
}
void AndroidPipelineCache::prewarm(skgpu::graphite::Context* context, VkFormat format) {
    using namespace skgpu::graphite;
    auto& s = *state;
    const auto start = Clock::now();
    auto precompile = context->makePrecompileContext();
    if (!precompile) return;
    auto bytes = s.payload("pipeline.keys", keyMagic);
    std::vector<std::vector<uint8_t>> saved;
    // Keys refer to stable runtime-effect indices. A larger append-only catalog
    // is safe, but a reordered, truncated or unrelated catalog is not.
    decodeCatalogKeys(bytes, s.catalog, saved);
    size_t warmed = 0;
    for (const auto& key : saved) {
        auto data = SkData::MakeWithCopy(key.data(), key.size());
        if (precompile->precompile(data)) { ++warmed; s.remember(std::move(data)); }
    }
    RenderPassProperties passes[2];
    for (auto& pass : passes)
        pass.fDstCT = format == VK_FORMAT_B8G8R8A8_UNORM ? kBGRA_8888_SkColorType : kRGBA_8888_SkColorType;
    passes[1].fDSFlags = DepthStencilFlags::kDepth;
    const SkBlendMode blends[] = {SkBlendMode::kSrcOver, SkBlendMode::kSrc};
    const auto shapes = static_cast<DrawTypeFlags>(DrawTypeFlags::kAnalyticRRect |
        DrawTypeFlags::kPerEdgeAAQuad | DrawTypeFlags::kNonAAFillRect);
    PaintOptions solid; solid.setBlendModes(blends);
    Precompile(precompile.get(), solid, shapes, passes);
    const SkColorInfo colors[] = {SkColorInfo(kRGBA_8888_SkColorType, kPremul_SkAlphaType, nullptr)};
    const SkTileMode tiles[] = {SkTileMode::kClamp};
    const sk_sp<PrecompileShader> shaders[] = {
        PrecompileShaders::Image(PrecompileShaders::ImageShaderFlags::kNoAlphaNoCubic, colors, tiles)};
    PaintOptions image; image.setShaders(shaders); image.setBlendModes(blends);
    Precompile(precompile.get(), image, shapes, passes);
    PaintOptions text;
    Precompile(precompile.get(), text, static_cast<DrawTypeFlags>(DrawTypeFlags::kBitmapText_Mask |
        DrawTypeFlags::kBitmapText_Color | DrawTypeFlags::kSDFText), passes);
    SkDebugf("Android Vulkan prewarmed %zu/%zu saved keys and common UI pipelines in %.1f ms.\n",
             warmed, saved.size(), std::chrono::duration<double, std::milli>(Clock::now() - start).count());
    checkpoint(context, true);
}
void AndroidPipelineCache::checkpoint(skgpu::graphite::Context* context, bool force) {
    auto& s = *state;
    {
        std::lock_guard lock(s.mutex);
        if (!force && (!s.dirty || Clock::now() - s.changed < std::chrono::seconds(2))) return;
        s.dirty = false;
    }
    // Run on the application thread between frames, never in a driver callback
    // or SDL event watch. Persist before Android can discard a background app.
    context->syncPipelineData(maximumSize - 8);
    if (!s.nativeInstalled && s.loadedNative) store(*s.loadedNative);
    const auto catalog = runtimeEffectSources();
    const auto sources = encodeSources(catalog);
    const bool catalogSaved = sources.empty() || (!s.directory.empty()
        && writeFile(s.directory + "/runtime.effects", encode(sources, catalogMagic, abi)));
    if (!catalogSaved) SkDebugf("Android runtime-effect catalog write failed.\n");
    std::vector<uint8_t> keys;
    append64(keys, s.catalog.size()); append64(keys, checksum(encodeSources(s.catalog)));
    {
        std::lock_guard lock(s.mutex);
        for (const auto& key : s.keys) {
            append64(keys, key->size());
            const auto* data = static_cast<const uint8_t*>(key->data());
            keys.insert(keys.end(), data, data + key->size());
        }
    }
    if (catalogSaved && !s.directory.empty()
        && !writeFile(s.directory + "/pipeline.keys", encode(keys, keyMagic, abi)))
        SkDebugf("Android Graphite key write failed.\n");
    SkDebugf("Android pipeline checkpoint: runtime=%zu precompiled=%zu hits=%zu unkeyed=%zu effects=%zu keys=%zu.\n",
             s.runtimePipelines.load(), s.precompiledPipelines.load(), s.hits.load(), s.unkeyed.load(), catalog.size(), s.keys.size());
}
}
