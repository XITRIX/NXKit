#pragma once
#include <vulkan/vulkan.h>
#include <SDL3/SDL_log.h>
#include <algorithm>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace NXKit::Internal {
// Sparse attribution only. Timestamp boundaries can perturb tile scheduling;
// use ordinary frame diagnostics and SurfaceFlinger for clean comparisons.
class AndroidGpuDiagnostics {
    struct State {
        VkDevice device;
        PFN_vkCmdBeginRenderPass begin;
        PFN_vkCmdEndRenderPass end;
        PFN_vkCmdBindPipeline bind;
        PFN_vkCmdDraw draw;
        PFN_vkCmdDrawIndexed indexed;
        PFN_vkCreateGraphicsPipelines pipelines;
        PFN_vkCreateQueryPool create;
        PFN_vkDestroyQueryPool destroy;
        PFN_vkCmdResetQueryPool reset;
        PFN_vkCmdWriteTimestamp timestamp;
        PFN_vkGetQueryPoolResults results;
        double period;
        uint64_t mask;
        std::mutex mutex;
        std::unordered_map<uint64_t, std::string> names;
    };
    inline static std::shared_ptr<State> forwarding;
public:
    struct Capture {
        struct Pass {
            VkRect2D area;
            size_t draws = 0;
            std::vector<std::string> labels;
        };
        std::shared_ptr<State> state;
        VkQueryPool pool = VK_NULL_HANDLE;
        uint64_t frame;
        std::string phase;
        std::vector<Pass> passes;
        bool inside = false;
        ~Capture() { if (pool) state->destroy(state->device, pool, nullptr); }
        void complete(bool success) {
            if (!success || passes.empty()) return;
            std::vector<uint64_t> ticks(passes.size() * 2);
            if (state->results(state->device, pool, 0, uint32_t(ticks.size()), ticks.size() * sizeof(uint64_t),
                               ticks.data(), sizeof(uint64_t), VK_QUERY_RESULT_64_BIT) != VK_SUCCESS) return;
            for (size_t i = 0; i < passes.size(); ++i) {
                const auto& pass = passes[i];
                std::string labels;
                for (const auto& label : pass.labels) { if (!labels.empty()) labels += " | "; labels += label; }
                std::replace(labels.begin(), labels.end(), '\n', ' ');
                labels.resize(std::min<size_t>(labels.size(), 2400));
                SDL_Log("NXKIT_ANDROID_PASS frame=%llu phase=%s pass=%zu x=%d y=%d width=%u height=%u gpu_ms=%.4f draws=%zu labels=%s",
                    static_cast<unsigned long long>(frame), phase.c_str(), i,
                    pass.area.offset.x, pass.area.offset.y, pass.area.extent.width, pass.area.extent.height,
                    double((ticks[2*i+1] - ticks[2*i]) & state->mask) * state->period / 1e6,
                    pass.draws, labels.c_str());
            }
        }
    };
private:
    inline static thread_local Capture* active = nullptr;
    inline static thread_local uint64_t latestPipeline = 0;
    std::shared_ptr<State> state;
    static VKAPI_ATTR void VKAPI_CALL begin(VkCommandBuffer buffer, const VkRenderPassBeginInfo* info, VkSubpassContents contents) {
        if (active && active->passes.size() < 256) {
            if (active->passes.empty()) active->state->reset(buffer, active->pool, 0, 512);
            active->state->timestamp(buffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, active->pool, uint32_t(active->passes.size() * 2));
            active->passes.push_back({info->renderArea});
            active->inside = true;
        }
        forwarding->begin(buffer, info, contents);
    }
    static VKAPI_ATTR void VKAPI_CALL end(VkCommandBuffer buffer) {
        forwarding->end(buffer);
        if (active && active->inside) {
            active->state->timestamp(buffer, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, active->pool, uint32_t(active->passes.size() * 2 - 1));
            active->inside = false;
        }
    }
    static VKAPI_ATTR void VKAPI_CALL bind(VkCommandBuffer buffer, VkPipelineBindPoint point, VkPipeline pipeline) {
        forwarding->bind(buffer, point, pipeline);
        if (active && active->inside && point == VK_PIPELINE_BIND_POINT_GRAPHICS) {
            std::lock_guard lock(active->state->mutex);
            const auto name = active->state->names.find(uint64_t(pipeline));
            if (name != active->state->names.end()) {
                auto& labels = active->passes.back().labels;
                if (labels.size() < 12 && std::find(labels.begin(), labels.end(), name->second) == labels.end()) labels.push_back(name->second);
            }
        }
    }
    static VKAPI_ATTR void VKAPI_CALL draw(VkCommandBuffer buffer, uint32_t vertices, uint32_t instances, uint32_t firstVertex, uint32_t firstInstance) {
        if (active && active->inside) ++active->passes.back().draws;
        forwarding->draw(buffer, vertices, instances, firstVertex, firstInstance);
    }
    static VKAPI_ATTR void VKAPI_CALL indexed(VkCommandBuffer buffer, uint32_t indices, uint32_t instances, uint32_t firstIndex, int32_t offset, uint32_t firstInstance) {
        if (active && active->inside) ++active->passes.back().draws;
        forwarding->indexed(buffer, indices, instances, firstIndex, offset, firstInstance);
    }
    static VKAPI_ATTR VkResult VKAPI_CALL pipelines(VkDevice device, VkPipelineCache cache, uint32_t count,
            const VkGraphicsPipelineCreateInfo* infos, const VkAllocationCallbacks* allocator, VkPipeline* result) {
        const auto status = forwarding->pipelines(device, cache, count, infos, allocator, result);
        latestPipeline = status == VK_SUCCESS && count == 1 ? uint64_t(result[0]) : 0;
        return status;
    }
public:
    static void labelLatestPipeline(const std::string& label) {
        if (forwarding && latestPipeline && !label.empty()) {
            std::lock_guard lock(forwarding->mutex);
            forwarding->names[latestPipeline] = label;
        }
        latestPipeline = 0;
    }
    AndroidGpuDiagnostics(VkDevice device, PFN_vkGetDeviceProcAddr proc, float period, uint32_t validBits)
        : state(std::make_shared<State>()) {
        state->device = device; state->period = period;
        state->mask = validBits == 64 ? ~uint64_t(0) : (uint64_t(1) << validBits) - 1;
#define NXKIT_TRACE_PROC(field, type, name) state->field = reinterpret_cast<type>(proc(device, name))
        NXKIT_TRACE_PROC(begin, PFN_vkCmdBeginRenderPass, "vkCmdBeginRenderPass");
        NXKIT_TRACE_PROC(end, PFN_vkCmdEndRenderPass, "vkCmdEndRenderPass");
        NXKIT_TRACE_PROC(bind, PFN_vkCmdBindPipeline, "vkCmdBindPipeline");
        NXKIT_TRACE_PROC(draw, PFN_vkCmdDraw, "vkCmdDraw");
        NXKIT_TRACE_PROC(indexed, PFN_vkCmdDrawIndexed, "vkCmdDrawIndexed");
        NXKIT_TRACE_PROC(pipelines, PFN_vkCreateGraphicsPipelines, "vkCreateGraphicsPipelines");
        NXKIT_TRACE_PROC(create, PFN_vkCreateQueryPool, "vkCreateQueryPool");
        NXKIT_TRACE_PROC(destroy, PFN_vkDestroyQueryPool, "vkDestroyQueryPool");
        NXKIT_TRACE_PROC(reset, PFN_vkCmdResetQueryPool, "vkCmdResetQueryPool");
        NXKIT_TRACE_PROC(timestamp, PFN_vkCmdWriteTimestamp, "vkCmdWriteTimestamp");
        NXKIT_TRACE_PROC(results, PFN_vkGetQueryPoolResults, "vkGetQueryPoolResults");
#undef NXKIT_TRACE_PROC
        // Android owns one main rendering context. Keep forwarding alive until
        // after Graphite and all completion callbacks have been drained.
        forwarding = state;
    }
    ~AndroidGpuDiagnostics() { if (forwarding == state) forwarding.reset(); }
    PFN_vkVoidFunction wrap(const char* name, PFN_vkVoidFunction original) {
        if (!original) return original;
#define NXKIT_TRACE_WRAP(api, callback) if (std::strcmp(name, api) == 0) return reinterpret_cast<PFN_vkVoidFunction>(&callback)
        NXKIT_TRACE_WRAP("vkCmdBeginRenderPass", begin);
        NXKIT_TRACE_WRAP("vkCmdEndRenderPass", end);
        NXKIT_TRACE_WRAP("vkCmdBindPipeline", bind);
        NXKIT_TRACE_WRAP("vkCmdDraw", draw);
        NXKIT_TRACE_WRAP("vkCmdDrawIndexed", indexed);
        NXKIT_TRACE_WRAP("vkCreateGraphicsPipelines", pipelines);
#undef NXKIT_TRACE_WRAP
        return original;
    }
    std::shared_ptr<Capture> start(uint64_t frame, const char* phase) {
        if (!frame || frame % 120 || !state->mask || state->period <= 0) return nullptr;
        auto capture = std::make_shared<Capture>();
        capture->state = state; capture->frame = frame; capture->phase = phase;
        VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        info.queryType = VK_QUERY_TYPE_TIMESTAMP; info.queryCount = 512;
        if (state->create(state->device, &info, nullptr, &capture->pool) != VK_SUCCESS) return nullptr;
        active = capture.get();
        return capture;
    }
    void stop() { active = nullptr; }
};
}
