#include "SwitchPipelineCache.hpp"
#include "SwitchCacheFormat.hpp"
#include "SwitchCacheFile.hpp"
#include "SwitchShaderABI.hpp"
#include "../VulkanRuntimeEffectCache.hpp"
#include "include/core/SkData.h"
#include "include/gpu/graphite/Context.h"
#include "include/gpu/graphite/ContextOptions.h"
#include "include/gpu/graphite/PrecompileContext.h"
#include "include/gpu/graphite/precompile/PaintOptions.h"
#include "include/gpu/graphite/precompile/Precompile.h"
#include "include/gpu/graphite/precompile/PrecompileShader.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <cerrno>

namespace NXKit::Internal {
extern const unsigned char switchBakedPipelineCache[];
extern const std::size_t switchBakedPipelineCacheSize;
extern const unsigned char switchBakedPipelineKeys[];
extern const std::size_t switchBakedPipelineKeysSize;
extern const unsigned char switchBakedRuntimeEffects[];
extern const std::size_t switchBakedRuntimeEffectsSize;

namespace {
using namespace SwitchCacheFormat;
using namespace VulkanRuntimeEffectCache;
constexpr std::string_view abi = NXKIT_SWITCH_SHADER_ABI;

bool bundledOnly() {
    const auto* value = std::getenv("NXKIT_SWITCH_BUNDLED_CACHE_ONLY");
    return value && std::strcmp(value, "1") == 0;
}

std::vector<uint8_t> readFile(const std::string& path) {
    auto* file = std::fopen(path.c_str(), "rb");
    // Recover the last complete file if replacement was interrupted between
    // renaming the old destination aside and installing the new one.
    if (!file) file = std::fopen((path + ".previous").c_str(), "rb");
    if (!file) return {};
    std::vector<uint8_t> bytes;
    if (std::fseek(file, 0, SEEK_END) == 0) {
        const auto length = std::ftell(file);
        if (length >= 0 && static_cast<size_t>(length) <= maximumSize + headerSize &&
            std::fseek(file, 0, SEEK_SET) == 0) {
            bytes.resize(static_cast<size_t>(length));
            if (std::fread(bytes.data(), 1, bytes.size(), file) != bytes.size()) bytes.clear();
        }
    }
    std::fclose(file);
    return bytes;
}

bool writeFile(const std::string& path, std::span<const uint8_t> bytes) {
    if (bytes.empty()) return false;
    const auto temporary = path + ".tmp";
    auto* file = std::fopen(temporary.c_str(), "wb");
    if (!file) return false;
    bool success = std::fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();
    if (std::fflush(file) != 0) success = false;
    if (std::fclose(file) != 0) success = false;
    if (success) {
        struct FileOps {
            bool rename(const std::string& from, const std::string& to) {
                return std::rename(from.c_str(), to.c_str()) == 0;
            }
            bool remove(const std::string& file) {
                return std::remove(file.c_str()) == 0 || errno == ENOENT;
            }
            bool exists(const std::string& file) {
                std::error_code error;
                return std::filesystem::exists(file, error) && !error;
            }
        } operations;
        success = replaceSwitchCacheFile(operations, temporary, path);
    }
    if (!success) std::remove(temporary.c_str());
    return success;
}
} // namespace

SwitchPipelineCache::SwitchPipelineCache(const VkPhysicalDeviceProperties& properties, bool bake)
    : device(properties), directory("sdmc:/switch/NXKit/shaders/" + std::string(abi)),
      capture(bake), sharedBake(bake) {
    if (sharedBake) {
        directory = "sdmc:/switch/NXKit/shader-bake/" + std::string(abi) + "/shared";
    } else if (const auto* id = std::getenv("NXKIT_SWITCH_SHADER_BAKE_ID"); id) {
        const std::string_view run(id);
        if (run.size() == 32 && std::ranges::all_of(run, [](char c) {
                return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
            })) {
            verify = bundledOnly();
            capture = !verify;
            directory = "sdmc:/switch/NXKit/shader-bake/" + std::string(abi) + "/" + id;
        }
    }
    if (!verify) {
        std::error_code error;
        std::filesystem::create_directories(directory, error);
        if (error) SkDebugf("Switch shader cache directory unavailable: %s\n", error.message().c_str());
    }
    if (!sharedBake) {
        const auto bytes = decode({switchBakedRuntimeEffects, switchBakedRuntimeEffectsSize}, catalogMagic, abi);
        if (bytes.size() >= 8 && decodeSources(bytes.subspan(8), catalog) &&
            read64(bytes.first(8)) == catalog.size()) {
            for (const auto& source : catalog) {
                auto result = source.blender ? SkRuntimeEffect::MakeForBlender(SkString(source.source))
                                             : SkRuntimeEffect::MakeForShader(SkString(source.source));
                if (!result.effect) { catalog.clear(); effects.clear(); break; }
                effects.push_back(std::move(result.effect));
            }
        } else catalog.clear();
        const auto bundledCount = catalog.size();
        if (bundledCount) {
            installRuntimeEffectSources(catalog, effects);
            catalog.resize(bundledCount);
            effects.resize(bundledCount);
        }
    }
}

void SwitchPipelineCache::registerDiscoveredEffects() {
    snapshotRuntimeEffects(catalog, effects);
}

sk_sp<SkData> SwitchPipelineCache::load() {
    if (capture) {
        SkDebugf("Switch Vulkan shader capture starts with an empty cache.\n");
        return nullptr;
    }
    const auto nativePayload = [this](std::span<const uint8_t> bytes) -> std::span<const uint8_t> {
        const auto payload = decode(bytes, pipelineMagic, abi);
        constexpr auto headerSize = sizeof(VkPipelineCacheHeaderVersionOne);
        if (payload.size() <= headerSize) return {};
        VkPipelineCacheHeaderVersionOne header;
        std::memcpy(&header, payload.data(), headerSize);
        if (header.headerSize != headerSize || header.headerVersion != VK_PIPELINE_CACHE_HEADER_VERSION_ONE ||
            header.vendorID != device.vendorID || header.deviceID != device.deviceID ||
            std::memcmp(header.pipelineCacheUUID, device.pipelineCacheUUID, VK_UUID_SIZE))
            return {};
        return payload;
    };
    auto disk = bundledOnly() ? std::vector<uint8_t>{} : readFile(directory + "/pipeline.cache");
    auto payload = nativePayload(disk);
    hasPersistentCache = !payload.empty();
    const char* source = "SD";
    if (payload.empty()) {
        payload = nativePayload({switchBakedPipelineCache, switchBakedPipelineCacheSize});
        source = "bundled";
    }
    SkDebugf("Switch Vulkan %s pipeline cache: %zu bytes (ABI %.12s).\n",
             source, payload.size(), abi.data());
    loadedCache = payload.empty() ? nullptr : SkData::MakeWithCopy(payload.data(), payload.size());
    return loadedCache;
}

void SwitchPipelineCache::store(const SkData& data) {
    if (verify) return;
    auto bytes = encode({static_cast<const uint8_t*>(data.data()), data.size()}, pipelineMagic, abi);
    if (!writeFile(directory + "/pipeline.cache", bytes))
        SkDebugf("Switch Vulkan pipeline cache could not be saved.\n");
    else {
        hasPersistentCache = true;
        SkDebugf("Switch Vulkan saved %zu pipeline-cache bytes.\n", data.size());
    }
}

void SwitchPipelineCache::remember(sk_sp<SkData> data) {
    if (!data || !data->size() || data->size() > 1024 * 1024) return;
    std::lock_guard lock(mutex);
    if (keys.size() >= 4096 || keysBytes + data->size() > 4 * 1024 * 1024) return;
    for (const auto& key : keys)
        if (key->size() == data->size() && !std::memcmp(key->data(), data->data(), data->size())) return;
    keysBytes += data->size();
    keys.push_back(std::move(data));
}

void SwitchPipelineCache::configure(skgpu::graphite::ContextOptions& options) {
    options.fPersistentPipelineStorage = this;
    options.fUserDefinedKnownRuntimeEffects = {effects.data(), effects.size()};
    options.fPipelineCallbackContext = this;
    options.fPipelineCachingCallback = [](void* context,
            skgpu::graphite::ContextOptions::PipelineCacheOp operation, const std::string& label,
            uint32_t hash, bool fromPrecompile, sk_sp<SkData> data) {
        if (operation != skgpu::graphite::ContextOptions::PipelineCacheOp::kAddingPipeline) return;
        auto& self = *static_cast<SwitchPipelineCache*>(context);
        if (!fromPrecompile) {
            ++self.runtimePipelines;
            if (!data) ++self.unkeyedPipelines;
            if (self.verify)
                SkDebugf("NXKit shader coverage miss %08x %s%s\n", hash, label.c_str(), data ? "" : " (unkeyed)");
        }
        if (!self.verify) self.remember(std::move(data));
    };
}

void SwitchPipelineCache::prewarm(skgpu::graphite::Context* context, VkFormat format) {
    using namespace skgpu::graphite;
    auto precompile = context->makePrecompileContext();
    if (!precompile) return;
    auto disk = capture || bundledOnly() ? std::vector<uint8_t>{} : readFile(directory + "/pipeline.keys");
    auto payload = decode(disk, keysMagic, abi);
    if (payload.empty() && !capture)
        payload = decode({switchBakedPipelineKeys, switchBakedPipelineKeysSize}, keysMagic, abi);
    size_t warmed = 0;
    // Key indices depend on the exact runtime effect catalog used to bake them.
    std::vector<std::vector<uint8_t>> saved;
    decodeCatalogKeys(payload, catalog, saved);
    size_t replayed = 0;
    for (const auto& bytes : saved) {
        if (bundledOnly())
            SkDebugf("Switch Vulkan replaying pipeline key %zu/%zu.\n", ++replayed, saved.size());
        auto key = SkData::MakeWithCopy(bytes.data(), bytes.size());
        if (precompile->precompile(key)) { ++warmed; if (!verify) remember(std::move(key)); }
    }
    if (verify) {
        if (!saved.empty() && warmed == saved.size())
            SkDebugf("Switch Vulkan verified all bundled pipeline keys: %zu.\n", warmed);
        return;
    }
    RenderPassProperties passes[2];
    for (auto& pass : passes)
        pass.fDstCT = format == VK_FORMAT_B8G8R8A8_UNORM ? kBGRA_8888_SkColorType : kRGBA_8888_SkColorType;
    passes[1].fDSFlags = DepthStencilFlags::kDepth;
    const SkBlendMode blends[] = {SkBlendMode::kSrcOver, SkBlendMode::kSrc};
    const auto shapes = static_cast<DrawTypeFlags>(DrawTypeFlags::kAnalyticRRect |
                        DrawTypeFlags::kPerEdgeAAQuad | DrawTypeFlags::kNonAAFillRect);
    PaintOptions solid;
    solid.setBlendModes(blends);
    Precompile(precompile.get(), solid, shapes, passes);
    const SkColorInfo colors[] = {SkColorInfo(kRGBA_8888_SkColorType, kPremul_SkAlphaType, nullptr)};
    const SkTileMode tiles[] = {SkTileMode::kClamp};
    const sk_sp<PrecompileShader> images[] = {
        PrecompileShaders::Image(PrecompileShaders::ImageShaderFlags::kNoAlphaNoCubic, colors, tiles)};
    PaintOptions image;
    image.setShaders(images);
    image.setBlendModes(blends);
    Precompile(precompile.get(), image, shapes, passes);
    PaintOptions text;
    Precompile(precompile.get(), text,
        static_cast<DrawTypeFlags>(DrawTypeFlags::kBitmapText_Mask |
            DrawTypeFlags::kBitmapText_Color | DrawTypeFlags::kSDFText), passes);
    SkDebugf("Switch Vulkan prewarmed %zu saved pipeline keys plus common UI pipelines.\n", warmed);
}

bool SwitchPipelineCache::saveKeys() {
    if (verify) {
        SkDebugf("NXKit shader coverage: runtime=%zu unkeyed=%zu.\n",
                 runtimePipelines.load(), unkeyedPipelines.load());
        return true;
    }
    // An entirely warm run may not call PersistentPipelineStorage::store().
    // Install the bundled native cache on first exit even when no compilation
    // was needed, so later cache extraction does not depend on a cache miss.
    if (!hasPersistentCache && loadedCache) store(*loadedCache);
    const auto sources = encodeSources(catalog);
    if (sharedBake) {
        std::vector<uint8_t> payload;
        append64(payload, catalog.size());
        payload.insert(payload.end(), sources.begin(), sources.end());
        if (!writeFile(directory + "/runtime.effects", encode(payload, catalogMagic, abi))) {
            SkDebugf("Switch runtime effect catalog could not be saved.\n");
            return false;
        }
    }
    std::vector<uint8_t> payload;
    append64(payload, catalog.size());
    append64(payload, checksum(sources));
    {
        std::lock_guard lock(mutex);
        if (keys.empty()) return !sharedBake;
        for (const auto& key : keys) {
            append64(payload, key->size());
            const auto* begin = static_cast<const uint8_t*>(key->data());
            payload.insert(payload.end(), begin, begin + key->size());
        }
    }
    const auto bytes = encode(payload, keysMagic, abi);
    if (!writeFile(directory + "/pipeline.keys", bytes)) {
        SkDebugf("Switch Graphite pipeline keys could not be saved.\n");
        return false;
    }
    if (capture)
        SkDebugf("Switch Graphite saved %zu pipeline-key bytes for %zu runtime effects (%zu unkeyed pipelines).\n",
                 payload.size(), catalog.size(), unkeyedPipelines.load());
    return !sharedBake || hasPersistentCache;
}

} // namespace NXKit::Internal
