#include "SkiaCtx_android.hpp"
#include "AndroidWindowGeometry.hpp"
#include "AndroidPipelineCache.hpp"
#include "AndroidGpuDiagnostics.hpp"
#include <UIApplication.h>
#include <UIWindow.h>
#include "../../RenderPerformance.hpp"

#include <vulkan/vulkan.h>
#include <SDL3/SDL_vulkan.h>
#include <SDL3/SDL_log.h>
#include <android/native_window.h>
#include <dlfcn.h>
#include <CALayer.h>

#include "include/core/SkGraphics.h"
#include "include/core/SkColorSpace.h"
#include "include/core/SkSurface.h"
#include "include/core/SkCanvas.h"
#include "include/gpu/GpuTypes.h"
#include "include/gpu/graphite/BackendSemaphore.h"
#include "include/gpu/graphite/Context.h"
#include "include/gpu/graphite/ContextOptions.h"
#include "include/gpu/graphite/Recorder.h"
#include "include/gpu/graphite/Surface.h"
#include "include/gpu/graphite/vk/VulkanGraphiteContext.h"
#include "include/gpu/graphite/vk/VulkanGraphiteTypes.h"
#include "include/gpu/vk/VulkanBackendContext.h"
#include "include/gpu/vk/VulkanMemoryAllocator.h"
#include "include/gpu/vk/VulkanExtensions.h"
#include "include/gpu/vk/VulkanMutableTextureState.h"
#include "include/gpu/vk/VulkanPreferredFeatures.h"
#include "include/ports/SkFontMgr_android.h"
#include "include/ports/SkFontScanner_FreeType.h"
// Skia's allocator factory is private; keep it within the platform implementation.
#include "src/gpu/vk/vulkanmemoryallocator/VulkanMemoryAllocatorPriv.h"
#include "src/gpu/GpuTypesPriv.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string_view>
#include <string>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace NXKit;

namespace {

bool frameMetricsEnabled() {
    for (const auto* name : {"NXKIT_ANDROID_FRAME_METRICS", "NXKIT_ANDROID_PROFILE_REQUEST"})
        if (const auto value = std::getenv(name); value && std::string_view(value) == "1") return true;
    return false;
}

void logFramePerformance(const Internal::RenderPerformance& frame) {
    if (!frame.presented) return;
    SDL_Log("NXKIT_ANDROID_FRAME frame=%llu phase=%s total_ms=%.4f layout_ms=%.4f render_ms=%.4f acquire_ms=%.4f submit_ms=%.4f layers=%llu rejected=%llu bounded_masks=%llu isolated_masks=%llu prefix_pixels=%llu",
        static_cast<unsigned long long>(frame.frame), Internal::RenderPerformance::phase,
        frame.totalMs, frame.layoutMs, frame.renderMs, frame.acquireMs, frame.submitMs,
        static_cast<unsigned long long>(frame.layers), static_cast<unsigned long long>(frame.rejected),
        static_cast<unsigned long long>(frame.boundedMasks), static_cast<unsigned long long>(frame.isolatedMasks),
        static_cast<unsigned long long>(frame.preservedMaskPixels));
    static int count = 0;
    static double total = 0, render = 0, acquire = 0, submit = 0;
    total += frame.totalMs; render += frame.renderMs;
    acquire += frame.acquireMs; submit += frame.submitMs;
    if (++count == 120) {
        SDL_Log("NXKit frame CPU averages (ms): total=%.2f render=%.2f acquire=%.2f submit=%.2f",
            total/count, render/count, acquire/count, submit/count);
        count = 0; total = render = acquire = submit = 0;
    }
}

bool checkVk(VkResult result, const char* operation) {
    if (result == VK_SUCCESS) return true;
    SkDebugf("Android Vulkan %s failed: %d\n", operation, static_cast<int>(result));
    return false;
}

bool hasExtension(const std::vector<VkExtensionProperties>& extensions, const char* name) {
    return std::any_of(extensions.begin(), extensions.end(), [name](const auto& value) {
        return std::strcmp(value.extensionName, name) == 0;
    });
}

#define INSTANCE_PROCS(X) \
    X(DestroyInstance) X(EnumeratePhysicalDevices) X(GetPhysicalDeviceProperties) \
    X(GetPhysicalDeviceMemoryProperties) \
    X(GetPhysicalDeviceQueueFamilyProperties) X(GetPhysicalDeviceSurfaceSupportKHR) \
    X(GetPhysicalDeviceSurfaceCapabilitiesKHR) X(GetPhysicalDeviceSurfaceFormatsKHR) \
    X(EnumerateDeviceExtensionProperties) X(GetPhysicalDeviceFeatures2) \
    X(CreateDevice) X(DestroySurfaceKHR) X(GetDeviceProcAddr)
#define DEVICE_PROCS(X) \
    X(DestroyDevice) X(GetDeviceQueue) X(DeviceWaitIdle) \
    X(CreateSwapchainKHR) X(DestroySwapchainKHR) X(GetSwapchainImagesKHR) \
    X(AcquireNextImageKHR) X(QueuePresentKHR) X(CreateSemaphore) X(DestroySemaphore)

struct VulkanFunctions {
#define DECLARE(name) PFN_vk##name name = nullptr;
    INSTANCE_PROCS(DECLARE)
    DEVICE_PROCS(DECLARE)
#undef DECLARE
    bool loadInstance(VkInstance instance) {
#define LOAD(name) \
        name = reinterpret_cast<PFN_vk##name>(vkGetInstanceProcAddr(instance, "vk" #name)); \
        if (!name) { SkDebugf("Missing Vulkan instance function vk%s\n", #name); return false; }
        INSTANCE_PROCS(LOAD)
#undef LOAD
        return true;
    }
    bool loadDevice(VkDevice device) {
#define LOAD(name) \
        name = reinterpret_cast<PFN_vk##name>(GetDeviceProcAddr(device, "vk" #name)); \
        if (!name) { SkDebugf("Missing Vulkan device function vk%s\n", #name); return false; }
        DEVICE_PROCS(LOAD)
#undef LOAD
        return true;
    }
};
#undef INSTANCE_PROCS
#undef DEVICE_PROCS

} // namespace

struct SkiaCtx_android::GraphiteState {
    VulkanFunctions vk;
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    uint32_t queueFamily = 0;
    uint32_t timestampBits = 0;
    VkSurfaceKHR nativeSurface = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkExtent2D extent{};
    VkImageUsageFlags imageUsage = 0;
    bool directSurface = false;
    struct Image {
        VkImage image = VK_NULL_HANDLE;
        // Presentation consumes this semaphore before the same image can be
        // acquired again. Keep one per image, not one per CPU frame.
        VkSemaphore rendered = VK_NULL_HANDLE;
        sk_sp<SkSurface> surface;
    };
    std::vector<Image> images;
    sk_sp<SkSurface> renderSurface;
    VkSemaphore acquired = VK_NULL_HANDLE;
    uint32_t imageIndex = 0;
    bool frameAcquired = false;
    bool frameSubmitted = false;
    bool failed = false;
    bool wasBackground = false;
    FrameClock::time_point lastPresented{};
    bool profile = false;
    bool passProfile = false;
    int profileCount = 0;
    double profileFlush = 0, profilePresent = 0;
    sk_sp<skgpu::VulkanMemoryAllocator> allocator;
    std::unique_ptr<Internal::AndroidPipelineCache> pipelineCache;
    std::unique_ptr<Internal::AndroidGpuDiagnostics> diagnostics;
    std::unique_ptr<skgpu::graphite::Context> context;
    std::unique_ptr<skgpu::graphite::Recorder> recorder;
};

SkiaCtx_android::SkiaCtx_android() : SkiaCtx_sdlBase() {
    SkGraphics::Init();
    fontMgr = SkFontMgr_New_Android(nullptr, SkFontScanner_Make_FreeType());
    if (!fontMgr) fontMgr = SkFontMgr::RefEmpty();
    if (!window || !initContext()) {
        if (graphite) graphite->failed = true;
        destroyContext();
        throw std::runtime_error("Android Graphite/Vulkan initialization failed; Vulkan 1.1 is required");
    }
    if (!SDL_AddEventWatch(watchLifecycle, this)) {
        destroyContext();
        throw std::runtime_error("Could not watch Android lifecycle events");
    }
    if (frameMetricsEnabled() && !Internal::RenderPerformance::observer) {
        Internal::RenderPerformance::observer = logFramePerformance;
    }
}

SkiaCtx_android::~SkiaCtx_android() {
    if (Internal::RenderPerformance::observer == logFramePerformance) Internal::RenderPerformance::observer = nullptr;
    SDL_RemoveEventWatch(watchLifecycle, this);
    destroyContext();
}

void SkiaCtx_android::destroyContext() {
    surface.reset();
    if (graphite) {
        auto& g = *graphite;
        finishGraphiteWork(g.context.get(), g.recorder.get());
        if (g.device && g.vk.DeviceWaitIdle) g.vk.DeviceWaitIdle(g.device);
        destroySwapchain();
        if (g.recorder) g.recorder->freeGpuResources();
        g.recorder.reset();
        if (g.context) {
            if (g.pipelineCache) g.pipelineCache->checkpoint(g.context.get(), true);
            g.context->freeGpuResources();
            g.context->submit(skgpu::graphite::SyncToCpu::kYes);
            g.context->syncPipelineData();
        }
        g.context.reset();
        g.diagnostics.reset();
        if (g.pipelineCache) SkDebugf("Android pipeline shutdown complete.\n");
        g.pipelineCache.reset();
        g.allocator.reset();
        if (g.device && g.vk.DestroyDevice) g.vk.DestroyDevice(g.device, nullptr);
        if (g.nativeSurface && g.vk.DestroySurfaceKHR)
            g.vk.DestroySurfaceKHR(g.instance, g.nativeSurface, nullptr);
        if (g.instance && g.vk.DestroyInstance) g.vk.DestroyInstance(g.instance, nullptr);
        graphite.reset();
    }
}

bool SkiaCtx_android::initContext() {
    graphite = std::make_unique<GraphiteState>();
    auto& g = *graphite;
    g.profile = frameMetricsEnabled();
    if (const auto value = std::getenv("NXKIT_ANDROID_PASS_REQUEST"))
        g.passProfile = std::string_view(value) == "1";
    auto enumerateExtensions = reinterpret_cast<PFN_vkEnumerateInstanceExtensionProperties>(
        vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceExtensionProperties"));
    auto createInstance = reinterpret_cast<PFN_vkCreateInstance>(
        vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkCreateInstance"));
    if (!enumerateExtensions || !createInstance) return false;

    uint32_t count = 0;
    if (!checkVk(enumerateExtensions(nullptr, &count, nullptr), "enumerate instance extensions"))
        return false;
    std::vector<VkExtensionProperties> available(count);
    if (!checkVk(enumerateExtensions(nullptr, &count, available.data()), "read instance extensions"))
        return false;
    Uint32 extensionCount = 0;
    const auto requiredExtensions = SDL_Vulkan_GetInstanceExtensions(&extensionCount);
    if (!requiredExtensions || !extensionCount) return false;
    for (Uint32 i = 0; i < extensionCount; ++i) {
        const auto name = requiredExtensions[i];
        if (!hasExtension(available, name)) {
            SkDebugf("Android driver is missing required instance extension %s\n", name);
            return false;
        }
    }

    constexpr uint32_t apiVersion = VK_API_VERSION_1_1;
    skgpu::VulkanPreferredFeatures preferred;
    preferred.init(apiVersion);
    std::vector<const char*> instanceExtensions(requiredExtensions, requiredExtensions + extensionCount);
    preferred.addToInstanceExtensions(available.data(), available.size(), instanceExtensions);
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "NXKit";
    app.apiVersion = apiVersion;
    VkInstanceCreateInfo instanceInfo{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    instanceInfo.pApplicationInfo = &app;
    instanceInfo.enabledExtensionCount = static_cast<uint32_t>(instanceExtensions.size());
    instanceInfo.ppEnabledExtensionNames = instanceExtensions.data();
    if (!checkVk(createInstance(&instanceInfo, nullptr, &g.instance), "create instance") ||
        !g.vk.loadInstance(g.instance)) return false;

    if (!SDL_Vulkan_CreateSurface(window, g.instance, nullptr, &g.nativeSurface)) return false;

    if (!checkVk(g.vk.EnumeratePhysicalDevices(g.instance, &count, nullptr),
                 "enumerate physical devices") || !count) return false;
    std::vector<VkPhysicalDevice> devices(count);
    if (!checkVk(g.vk.EnumeratePhysicalDevices(g.instance, &count, devices.data()),
                 "read physical devices")) return false;
    for (auto device : devices) {
        VkPhysicalDeviceProperties properties{};
        g.vk.GetPhysicalDeviceProperties(device, &properties);
        if (properties.apiVersion < apiVersion) continue;
        uint32_t familyCount = 0;
        g.vk.GetPhysicalDeviceQueueFamilyProperties(device, &familyCount, nullptr);
        std::vector<VkQueueFamilyProperties> families(familyCount);
        g.vk.GetPhysicalDeviceQueueFamilyProperties(device, &familyCount, families.data());
        for (uint32_t family = 0; family < familyCount; ++family) {
            VkBool32 present = VK_FALSE;
            if (families[family].queueCount &&
                (families[family].queueFlags & VK_QUEUE_GRAPHICS_BIT) &&
                g.vk.GetPhysicalDeviceSurfaceSupportKHR(device, family, g.nativeSurface, &present)
                    == VK_SUCCESS && present) {
                g.physicalDevice = device;
                g.queueFamily = family;
                g.timestampBits = families[family].timestampValidBits;
                SkDebugf("Android Vulkan GPU: %s (API %u.%u.%u)\n", properties.deviceName,
                         VK_VERSION_MAJOR(properties.apiVersion),
                         VK_VERSION_MINOR(properties.apiVersion),
                         VK_VERSION_PATCH(properties.apiVersion));
                break;
            }
        }
        if (g.physicalDevice) break;
    }
    if (!g.physicalDevice) return false;
    if (!checkVk(g.vk.EnumerateDeviceExtensionProperties(g.physicalDevice, nullptr, &count, nullptr),
                 "enumerate device extensions")) return false;
    available.resize(count);
    if (!checkVk(g.vk.EnumerateDeviceExtensionProperties(
            g.physicalDevice, nullptr, &count, available.data()), "read device extensions") ||
        !hasExtension(available, VK_KHR_SWAPCHAIN_EXTENSION_NAME)) return false;
    VkPhysicalDeviceFeatures2 supported{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    preferred.addFeaturesToQuery(available.data(), available.size(), supported);
    g.vk.GetPhysicalDeviceFeatures2(g.physicalDevice, &supported);
    VkPhysicalDeviceFeatures2 enabled{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    std::vector<const char*> deviceExtensions{VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    preferred.addFeaturesToEnable(deviceExtensions, enabled);
    // Cache-only pipeline probes produce misleading "shader compilation
    // failed" messages on the tested Adreno driver. Ordinary pipeline creation
    // still uses the driver's cache and avoids that optional probe path.
    for (auto* feature = static_cast<VkBaseOutStructure*>(enabled.pNext);
         feature; feature = feature->pNext) {
        if (feature->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_CREATION_CACHE_CONTROL_FEATURES) {
            reinterpret_cast<VkPhysicalDevicePipelineCreationCacheControlFeatures*>(feature)
                ->pipelineCreationCacheControl = VK_FALSE;
        }
    }
    // Core features used by Graphite; never enable an unsupported feature.
    enabled.features.dualSrcBlend = supported.features.dualSrcBlend;
    enabled.features.sampleRateShading = supported.features.sampleRateShading;
    enabled.features.drawIndirectFirstInstance = supported.features.drawIndirectFirstInstance;

    const float priority = 1;
    VkDeviceQueueCreateInfo queueInfo{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    queueInfo.queueFamilyIndex = g.queueFamily;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;
    VkDeviceCreateInfo deviceInfo{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    deviceInfo.pNext = &enabled;
    deviceInfo.queueCreateInfoCount = 1;
    deviceInfo.pQueueCreateInfos = &queueInfo;
    deviceInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
    deviceInfo.ppEnabledExtensionNames = deviceExtensions.data();
    if (!checkVk(g.vk.CreateDevice(g.physicalDevice, &deviceInfo, nullptr, &g.device),
                 "create device") || !g.vk.loadDevice(g.device)) return false;
    g.vk.GetDeviceQueue(g.device, g.queueFamily, 0, &g.queue);
    VkPhysicalDeviceProperties properties{};
    g.vk.GetPhysicalDeviceProperties(g.physicalDevice, &properties);
    if (g.passProfile) g.diagnostics = std::make_unique<Internal::AndroidGpuDiagnostics>(
        g.device, g.vk.GetDeviceProcAddr, properties.limits.timestampPeriod, g.timestampBits);

    const skgpu::VulkanGetProc getProc = [&g](const char* name, VkInstance instance, VkDevice device) {
        const auto proc = device ? g.vk.GetDeviceProcAddr(device, name)
                                 : vkGetInstanceProcAddr(instance, name);
        return g.diagnostics ? g.diagnostics->wrap(name, proc) : proc;
    };
    skgpu::VulkanExtensions extensions;
    extensions.init(getProc, g.instance, g.physicalDevice,
                    static_cast<uint32_t>(instanceExtensions.size()), instanceExtensions.data(),
                    static_cast<uint32_t>(deviceExtensions.size()), deviceExtensions.data());
    skgpu::VulkanBackendContext backend;
    backend.fInstance = g.instance;
    backend.fPhysicalDevice = g.physicalDevice;
    backend.fDevice = g.device;
    backend.fQueue = g.queue;
    backend.fGraphicsQueueIndex = g.queueFamily;
    backend.fMaxAPIVersion = apiVersion;
    backend.fVkExtensions = &extensions;
    backend.fDeviceFeatures2 = &enabled;
    backend.fGetProc = getProc;
    g.allocator = skgpu::VulkanMemoryAllocators::Make(backend, skgpu::ThreadSafe::kNo);
    if (!g.allocator) return false;
    backend.fMemoryAllocator = g.allocator;
    skgpu::graphite::ContextOptions options;
    // Coverage AA retains native-resolution edges without a full-image MSAA
    // load/resolve whenever a backdrop splits the root render pass. In
    // particular, Qualcomm's required full-image MSAA workaround is expensive.
    // Keep the original path available for device comparisons and fallback.
    const auto msaa = std::getenv("NXKIT_ANDROID_MSAA");
    options.fInternalMultisampleCount = msaa && std::string_view(msaa) == "1"
        ? skgpu::graphite::SampleCount::k4 : skgpu::graphite::SampleCount::k1;
    g.pipelineCache = std::make_unique<Internal::AndroidPipelineCache>(properties,
        g.diagnostics ? Internal::AndroidGpuDiagnostics::labelLatestPipeline : nullptr);
    g.pipelineCache->configure(options);
    options.fRequireOrderedRecordings = true;
    g.context = skgpu::graphite::ContextFactory::MakeVulkan(backend, options);
    if (!g.context) return false;
    g.recorder = createGraphiteRecorder(g.context.get());
    if (!g.recorder || !configureSurface()) return false;
    g.pipelineCache->prewarm(g.context.get(), g.format);
    SkDebugf("Android Graphite/Vulkan ready (%ux%u).\n", g.extent.width, g.extent.height);
    return true;
}

void SkiaCtx_android::destroySwapchain() {
    if (!graphite || !graphite->device) return;
    auto& g = *graphite;
    // Caller must first finish Graphite work and wait for device/presentation.
    surface.reset();
    g.renderSurface.reset();
    for (auto& image : g.images) {
        image.surface.reset();
        if (image.rendered) g.vk.DestroySemaphore(g.device, image.rendered, nullptr);
    }
    g.images.clear();
    if (g.acquired) g.vk.DestroySemaphore(g.device, g.acquired, nullptr);
    g.acquired = VK_NULL_HANDLE;
    if (g.swapchain) g.vk.DestroySwapchainKHR(g.device, g.swapchain, nullptr);
    g.swapchain = VK_NULL_HANDLE;
    g.frameAcquired = g.frameSubmitted = false;
}

bool SkiaCtx_android::configureSurface() {
    auto& g = *graphite;
    if (!g.device || !g.nativeSurface) return false;
    if (g.swapchain) {
        if (!finishGraphiteWork(g.context.get(), g.recorder.get()) ||
            !checkVk(g.vk.DeviceWaitIdle(g.device), "wait before resize")) return false;
        destroySwapchain();
    }
    VkSurfaceCapabilitiesKHR caps{};
    if (!checkVk(g.vk.GetPhysicalDeviceSurfaceCapabilitiesKHR(
            g.physicalDevice, g.nativeSurface, &caps), "query surface capabilities")) return false;
    uint32_t count = 0;
    if (!checkVk(g.vk.GetPhysicalDeviceSurfaceFormatsKHR(
            g.physicalDevice, g.nativeSurface, &count, nullptr), "query surface formats") ||
        count == 0) return false;
    std::vector<VkSurfaceFormatKHR> formats(count);
    if (!checkVk(g.vk.GetPhysicalDeviceSurfaceFormatsKHR(
            g.physicalDevice, g.nativeSurface, &count, formats.data()), "read surface formats"))
        return false;
    auto format = std::find_if(formats.begin(), formats.end(), [](const auto& value) {
        return value.format == VK_FORMAT_R8G8B8A8_UNORM &&
               value.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    });
    if (format == formats.end()) format = std::find_if(formats.begin(), formats.end(),
        [](const auto& value) { return value.format == VK_FORMAT_B8G8R8A8_UNORM; });
    if (format == formats.end()) {
        SkDebugf("Android surface has no supported unorm RGBA/BGRA format.\n");
        return false;
    }
    g.format = format->format;
    const auto size = pixelSize();
    if (size.width <= 0 || size.height <= 0) return false;
    _size = size;
    g.extent = caps.currentExtent;
    if (g.extent.width == std::numeric_limits<uint32_t>::max()) {
        g.extent = {
            std::clamp(static_cast<uint32_t>(size.width),
                       caps.minImageExtent.width, caps.maxImageExtent.width),
            std::clamp(static_cast<uint32_t>(size.height),
                       caps.minImageExtent.height, caps.maxImageExtent.height)};
    }
    if (!g.extent.width || !g.extent.height) return false;
    // Backdrop filters need sampling and texture copies. Draw directly when
    // the native surface supports both, retaining an intermediate otherwise.
    g.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT;
    if ((caps.supportedUsageFlags & g.imageUsage) != g.imageUsage) {
        SkDebugf("Android swapchain lacks required color/input attachment usage flags.\n");
        return false;
    }
    constexpr VkImageUsageFlags backdropUsage = VK_IMAGE_USAGE_SAMPLED_BIT |
        VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    const auto forceIntermediate = std::getenv("NXKIT_ANDROID_INTERMEDIATE_SURFACE");
    g.directSurface = (!forceIntermediate || std::string_view(forceIntermediate) != "1")
        && (caps.supportedUsageFlags & backdropUsage) == backdropUsage;
    if (g.directSurface) g.imageUsage |= backdropUsage;
    if (g.profile) SDL_Log("NXKit Vulkan surface: direct=%d supported_usage=0x%x usage=0x%x",
                           g.directSurface, caps.supportedUsageFlags, g.imageUsage);
    uint32_t imageCount = std::max(caps.minImageCount, 3u);
    if (caps.maxImageCount) imageCount = std::min(imageCount, caps.maxImageCount);
    VkSwapchainCreateInfoKHR info{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    info.surface = g.nativeSurface;
    info.minImageCount = imageCount;
    info.imageFormat = g.format;
    info.imageColorSpace = format->colorSpace;
    info.imageExtent = g.extent;
    info.imageArrayLayers = 1;
    info.imageUsage = g.imageUsage;
    info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    // NXKit draws in the current SDL orientation. Ask the compositor to rotate
    // from identity rather than claiming that we pre-rotated the image ourselves.
    if (!(caps.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR)) {
        SkDebugf("Android Vulkan surface does not support identity presentation.\n");
        return false;
    }
    info.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    info.compositeAlpha = (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)
        ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR
        : static_cast<VkCompositeAlphaFlagBitsKHR>(
            caps.supportedCompositeAlpha & (~caps.supportedCompositeAlpha + 1u));
    info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    info.clipped = VK_TRUE;
    if (!checkVk(g.vk.CreateSwapchainKHR(g.device, &info, nullptr, &g.swapchain),
                 "create swapchain")) return false;
    if (!checkVk(g.vk.GetSwapchainImagesKHR(g.device, g.swapchain, &count, nullptr),
                 "query swapchain images") || count == 0) return false;
    std::vector<VkImage> images(count);
    if (!checkVk(g.vk.GetSwapchainImagesKHR(g.device, g.swapchain, &count, images.data()),
                 "read swapchain images")) return false;
    g.images.resize(count);
    for (uint32_t index = 0; index < count; ++index) {
        auto& image = g.images[index];
        image.image = images[index];
        VkSemaphoreCreateInfo semaphoreInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        if (!checkVk(g.vk.CreateSemaphore(g.device, &semaphoreInfo, nullptr, &image.rendered),
                     "create render semaphore")) return false;
        skgpu::graphite::VulkanTextureInfo texture;
        texture.fFormat = g.format;
        texture.fImageUsageFlags = g.imageUsage;
        auto backendTexture = skgpu::graphite::BackendTextures::MakeVulkan(
            SkISize::Make(g.extent.width, g.extent.height), texture,
            VK_IMAGE_LAYOUT_UNDEFINED, g.queueFamily, image.image, {});
        image.surface = SkSurfaces::WrapBackendTexture(g.recorder.get(), backendTexture,
                                                        nullptr, nullptr);
        if (!image.surface) return false;
    }
    if (!g.directSurface) {
        g.renderSurface = SkSurfaces::RenderTarget(g.recorder.get(),
            SkImageInfo::MakeN32Premul(g.extent.width, g.extent.height));
        if (!g.renderSurface) return false;
    }
    return true;
}

sk_sp<SkSurface> SkiaCtx_android::getBackbufferSurface() {
    if (!graphite || graphite->failed || _background.load() || _recreateSurface.load()) return nullptr;
    if (!graphite->swapchain && !configureSurface()) {
        _recreateSurface = true;
        return nullptr;
    }
    auto& g = *graphite;
    if (surface) return surface;
    const auto size = pixelSize();
    if (size.width != _size.width || size.height != _size.height ||
        size.width != g.extent.width || size.height != g.extent.height) {
        if (!configureSurface()) {
            _recreateSurface = true;
            return nullptr;
        }
    }
    // SDL's resize event can precede the compositor's native surface update.
    // Keep retrying that transition instead of caching a mismatched extent and
    // stretching/cropping the new point geometry into the previous orientation.
    if (size.width != g.extent.width || size.height != g.extent.height) return nullptr;
    VkSemaphoreCreateInfo info{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    if (!checkVk(g.vk.CreateSemaphore(g.device, &info, nullptr, &g.acquired),
                 "create acquire semaphore")) { g.failed = true; return nullptr; }
    // Bound the wait so a disappearing/occluded Android surface cannot prevent
    // the application thread from pumping pause/quit events indefinitely.
    const auto result = g.vk.AcquireNextImageKHR(g.device, g.swapchain, 100000000,
                                                 g.acquired, VK_NULL_HANDLE, &g.imageIndex);
    if (result == VK_TIMEOUT || result == VK_NOT_READY) {
        g.vk.DestroySemaphore(g.device, g.acquired, nullptr);
        g.acquired = VK_NULL_HANDLE;
        return nullptr;
    }
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_ERROR_SURFACE_LOST_KHR) {
        g.vk.DestroySemaphore(g.device, g.acquired, nullptr);
        g.acquired = VK_NULL_HANDLE;
        _recreateSurface = true;
        return nullptr;
    }
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        checkVk(result, "acquire image");
        g.failed = true;
        return nullptr;
    }
    g.frameAcquired = true;
    g.frameSubmitted = false;
    surface = g.directSurface ? g.images[g.imageIndex].surface : g.renderSurface;
    return surface;
}

void SkiaCtx_android::flushAndSubmit(sk_sp<SkSurface> frameSurface) {
    auto& g = *graphite;
    const auto start = g.profile ? FrameClock::now() : FrameClock::time_point{};
    if (!g.frameAcquired || g.failed || !frameSurface) return;
    const auto target = g.images[g.imageIndex].surface;
    if (frameSurface != target) {
        auto image = SkSurfaces::AsImage(frameSurface);
        if (!image) { g.failed = true; return; }
        target->getCanvas()->clear(SK_ColorTRANSPARENT);
        target->getCanvas()->drawImage(image, 0, 0);
    }
    auto wait = skgpu::graphite::BackendSemaphores::MakeVulkan(g.acquired);
    auto signal = skgpu::graphite::BackendSemaphores::MakeVulkan(g.images[g.imageIndex].rendered);
    auto state = skgpu::MutableTextureStates::MakeVulkan(
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, g.queueFamily);
    skgpu::graphite::InsertRecordingInfo info;
    info.fTargetSurface = target.get();
    info.fTargetTextureState = &state;
    info.fNumWaitSemaphores = info.fNumSignalSemaphores = 1;
    info.fWaitSemaphores = &wait;
    info.fSignalSemaphores = &signal;
    struct AcquireRelease {
        PFN_vkDestroySemaphore destroy;
        VkDevice device;
        VkSemaphore semaphore;
        uint64_t frame = 0;
        std::string phase;
        std::shared_ptr<Internal::AndroidGpuDiagnostics::Capture> capture;
    };
    info.fFinishedContext = new AcquireRelease{g.vk.DestroySemaphore, g.device, g.acquired};
    info.fFinishedProc = [](void* pointer, skgpu::CallbackResult) {
        std::unique_ptr<AcquireRelease> release(static_cast<AcquireRelease*>(pointer));
        release->destroy(release->device, release->semaphore, nullptr);
    };
    if (g.profile && (g.context->supportedGpuStats() & skgpu::GpuStatsFlags::kElapsedTime)) {
        auto* release = static_cast<AcquireRelease*>(info.fFinishedContext);
        if (const auto frame = Internal::RenderPerformance::current) release->frame = frame->frame;
        release->phase = Internal::RenderPerformance::phase;
        if (g.diagnostics) release->capture = g.diagnostics->start(release->frame, release->phase.c_str());
        info.fGpuStatsFlags = skgpu::GpuStatsFlags::kElapsedTime;
        info.fFinishedProc = nullptr;
        info.fFinishedWithStatsProc = [](void* pointer, skgpu::CallbackResult result, const skgpu::GpuStats& stats) {
            std::unique_ptr<AcquireRelease> release(static_cast<AcquireRelease*>(pointer));
            release->destroy(release->device, release->semaphore, nullptr);
            if (release->capture) release->capture->complete(result == skgpu::CallbackResult::kSuccess);
            SDL_Log("NXKIT_ANDROID_GPU frame=%llu phase=%s gpu_ms=%.4f success=%d",
                static_cast<unsigned long long>(release->frame), release->phase.c_str(),
                double(stats.elapsedTime) / 1e6, result == skgpu::CallbackResult::kSuccess);
        };
    }
    // The finished callback takes ownership only once insertRecording is called.
    // flushAndSubmitFrame always snaps before insertion, so keep failure cleanup
    // in the submission helper's documented callback contract.
    g.acquired = VK_NULL_HANDLE;
    g.frameSubmitted = flushAndSubmitFrame(target, info);
    if (g.diagnostics) g.diagnostics->stop();
    if (g.profile)
        g.profileFlush += std::chrono::duration<double, std::milli>(FrameClock::now() - start).count();
    if (!g.frameSubmitted) g.failed = true;
}

void SkiaCtx_android::swapBuffers() {
    if (!graphite || graphite->failed || !graphite->frameSubmitted) return;
    auto& g = *graphite;
    VkPresentInfoKHR info{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    info.waitSemaphoreCount = 1;
    info.pWaitSemaphores = &g.images[g.imageIndex].rendered;
    info.swapchainCount = 1;
    info.pSwapchains = &g.swapchain;
    info.pImageIndices = &g.imageIndex;
    const auto start = g.profile ? FrameClock::now() : FrameClock::time_point{};
    const auto result = g.vk.QueuePresentKHR(g.queue, &info);
    g.lastPresented = FrameClock::now();
    if (g.profile) {
        g.profilePresent += std::chrono::duration<double, std::milli>(FrameClock::now() - start).count();
        if (++g.profileCount == 120) {
            SDL_Log("NXKit Vulkan CPU averages (ms): flush=%.2f present=%.2f",
                    g.profileFlush / 120, g.profilePresent / 120);
            g.profileCount = 0;
            g.profileFlush = g.profilePresent = 0;
        }
    }
    surface.reset();
    g.frameAcquired = g.frameSubmitted = false;
    // Identity presentation may remain SUBOPTIMAL on a rotated Android display
    // while still presenting correctly. Rebuilding in that state every frame
    // stalls the GPU and invalidates the retained scene. Resize and OUT_OF_DATE
    // already trigger a rebuild when one is actually required.
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_ERROR_SURFACE_LOST_KHR) {
        _recreateSurface = true;
        if (UIApplication::shared)
            if (auto window = UIApplication::shared->keyWindow.lock()) window->layer()->setNeedsDisplay();
    } else if (result != VK_SUBOPTIMAL_KHR && !checkVk(result, "present")) {
        g.failed = true;
    }
}

skgpu::graphite::Context* SkiaCtx_android::graphiteContext() {
    return graphite ? graphite->context.get() : nullptr;
}
skgpu::graphite::Recorder* SkiaCtx_android::graphiteRecorder() {
    return graphite ? graphite->recorder.get() : nullptr;
}
UIUserInterfaceStyle SkiaCtx_android::getThemeMode() {
    return SDL_GetSystemTheme() == SDL_SYSTEM_THEME_DARK
        ? UIUserInterfaceStyle::dark : UIUserInterfaceStyle::light;
}
NXSize SkiaCtx_android::pixelSize() {
    int width = 0, height = 0;
    if (window) SDL_GetWindowSizeInPixels(window, &width, &height);
    return {static_cast<NXFloat>(width), static_cast<NXFloat>(height)};
}
NXSize SkiaCtx_android::getSize() { return pixelSize() / getScaleFactor(); }
float SkiaCtx_android::getScaleFactor() {
    const auto scale = window ? SDL_GetWindowDisplayScale(window) : 1.0f;
    return Internal::androidPointScale(scale, _extraScaleFactor);
}
void SkiaCtx_android::setTargetFrameRate(int frameRate) {
    SkiaCtx::setTargetFrameRate(frameRate);
    // Resolve dynamically so the backend still loads on API 29. The Frame Rate
    // API is available from API 30; older Android keeps its system-selected mode.
    using SetFrameRate = int32_t (*)(ANativeWindow*, float, int8_t);
    static const auto setRate = reinterpret_cast<SetFrameRate>(
        dlsym(RTLD_DEFAULT, "ANativeWindow_setFrameRate"));
    if (!window || !setRate) return;
    auto* native = SDL_GetPointerProperty(SDL_GetWindowProperties(window),
        SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, nullptr);
    int rate = frameRate > 30 ? frameRate : 0;
    const auto now = FrameClock::now();
    if (rate >= _requestedNativeRate && rate > 0)
        _nativeRateHoldUntil = now + std::chrono::milliseconds(250);
    else if (now < _nativeRateHoldUntil)
        rate = std::max(rate, _requestedNativeRate);
    if (!native || (_rateWindow == native && _requestedNativeRate == rate)) return;
    if (setRate(static_cast<ANativeWindow*>(native), float(rate),
                ANATIVEWINDOW_FRAME_RATE_COMPATIBILITY_DEFAULT) == 0) {
        _rateWindow = native;
        _requestedNativeRate = rate;
    }
}
UIEdgeInsets SkiaCtx_android::deviceSafeAreaInsets() {
    SDL_Rect safe{};
    int width = 0, height = 0;
    if (!window || !SDL_GetWindowSize(window, &width, &height) ||
        !SDL_GetWindowSafeArea(window, &safe)) return {};
    const auto size = getSize();
    return Internal::androidSafeArea(size, width, height, safe.x, safe.y, safe.w, safe.h);
}

bool SDLCALL SkiaCtx_android::watchLifecycle(void* data, SDL_Event* event) {
    auto* self = static_cast<SkiaCtx_android*>(data);
    // Event watches may run on another thread. Defer all GPU/UI work to prepareFrame.
    if (event->type == SDL_EVENT_WILL_ENTER_BACKGROUND) {
        self->_background = true;
        self->_recreateSurface = true;
    } else if (event->type == SDL_EVENT_DID_ENTER_FOREGROUND) {
        self->_background = false;
        self->_recreateSurface = true;
    }
    return true;
}

void SkiaCtx_android::prepareFrame() {
    if (!graphite || graphite->failed || _background.load() || !_recreateSurface.exchange(false)) return;
    auto& g = *graphite;
    _rateWindow = nullptr;
    finishGraphiteWork(g.context.get(), g.recorder.get());
    g.vk.DeviceWaitIdle(g.device);
    destroySwapchain();
    if (g.nativeSurface) SDL_Vulkan_DestroySurface(g.instance, g.nativeSurface, nullptr);
    g.nativeSurface = VK_NULL_HANDLE;
    if (!SDL_Vulkan_CreateSurface(window, g.instance, nullptr, &g.nativeSurface) || !configureSurface()) {
        _recreateSurface = true;
    }
    if (UIApplication::shared)
        if (auto window = UIApplication::shared->keyWindow.lock()) window->layer()->setNeedsDisplay();
}

bool SkiaCtx_android::platformRunLoop(std::function<bool()> loop) {
    if (!graphite || graphite->failed) return false;
    if (_background.load() && !graphite->wasBackground && graphite->pipelineCache)
        graphite->pipelineCache->checkpoint(graphite->context.get(), true);
    graphite->wasBackground = _background.load();
    currentRunLoopStartTimer = Timer();
    const bool running = loop();
    const bool forceCache = !running || (_background.load() && !graphite->wasBackground);
    // Cache I/O must not replace shader compilation with an interaction hitch.
    // Serialize during actual GPU idle, or before background/shutdown only.
    if (graphite->pipelineCache && (forceCache ||
        FrameClock::now() - graphite->lastPresented >= std::chrono::seconds(2)))
        graphite->pipelineCache->checkpoint(graphite->context.get(), forceCache);
    graphite->wasBackground = _background.load();
    return running;
}
std::unique_ptr<SkiaCtx> NXKit::MakeSkiaCtx() {
    return std::make_unique<SkiaCtx_android>();
}
