#pragma once
#include "include/gpu/graphite/PersistentPipelineStorage.h"
#include "include/private/gpu/vk/SkiaVulkan.h"
#include <memory>
#include <string>

namespace skgpu::graphite { class Context; struct ContextOptions; }
namespace NXKit::Internal {
class AndroidPipelineCache final : public skgpu::graphite::PersistentPipelineStorage {
public:
    using PipelineObserver = void (*)(const std::string&);
    explicit AndroidPipelineCache(const VkPhysicalDeviceProperties&, PipelineObserver = nullptr);
    ~AndroidPipelineCache() override;
    void configure(skgpu::graphite::ContextOptions&);
    void prewarm(skgpu::graphite::Context*, VkFormat);
    void checkpoint(skgpu::graphite::Context*, bool force = false);
    sk_sp<SkData> load() override;
    void store(const SkData&) override;
private:
    struct State;
    std::unique_ptr<State> state;
};
}
