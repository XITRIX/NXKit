#pragma once

#include "include/gpu/graphite/PersistentPipelineStorage.h"
#include "include/private/gpu/vk/SkiaVulkan.h"
#include "../../RuntimeEffectFactory.hpp"
#include <atomic>
#include <mutex>
#include <string>
#include <vector>

namespace skgpu::graphite { class Context; struct ContextOptions; }

namespace NXKit::Internal {

class SwitchPipelineCache final : public skgpu::graphite::PersistentPipelineStorage {
public:
    explicit SwitchPipelineCache(const VkPhysicalDeviceProperties&, bool sharedBake = false);
    void registerDiscoveredEffects();
    void configure(skgpu::graphite::ContextOptions&);
    void prewarm(skgpu::graphite::Context*, VkFormat);
    bool saveKeys();
    sk_sp<SkData> load() override;
    void store(const SkData&) override;
private:
    VkPhysicalDeviceProperties device;
    std::string directory;
    bool capture = false;
    bool verify = false;
    bool sharedBake = false;
    std::vector<RuntimeEffectSource> catalog;
    std::vector<sk_sp<SkRuntimeEffect>> effects;
    std::atomic_size_t runtimePipelines = 0;
    std::atomic_size_t unkeyedPipelines = 0;
    std::mutex mutex;
    std::vector<sk_sp<SkData>> keys;
    size_t keysBytes = 0;
    sk_sp<SkData> loadedCache;
    bool hasPersistentCache = false;
    void remember(sk_sp<SkData>);
};

} // namespace NXKit::Internal
