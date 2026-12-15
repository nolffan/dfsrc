/*
 * dfxr: see dfxr.h. One quad layer ("the screen"), 2.4 m wide, 2 m in front
 * of where the headset was when the session began.
 *
 * Each frame: DXVK's recorded work is flushed; on DXVK's own queue (locked
 * through its interop interface) the surface is blitted to an RGBA8 UNORM
 * image of ours (channel order and scale, no gamma change), then copied
 * byte for byte to the screen's swapchain image, which is sRGB: the game's
 * pixels are sRGB-encoded already, and a blit straight into an sRGB image
 * would encode them a second time.
 */
#include "dfxr.h"
#include "dxvk_interop.h"

#include <android/log.h>
#include <jni.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define XR_USE_PLATFORM_ANDROID
#define XR_USE_GRAPHICS_API_VULKAN
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

static FILE *s_Log;

extern "C" void dfxr_log(const char *fmt, ...)
{
    char line[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    __android_log_print(ANDROID_LOG_INFO, "dfxr", "%s", line);
    if (s_Log) { fputs(line, s_Log); fputc('\n', s_Log); fflush(s_Log); }
}

#define XR_CHECK(call) do { XrResult r_ = (call); if (XR_FAILED(r_)) { \
    dfxr_log("%s: %d", #call, (int)r_); return -1; } } while (0)
#define VK_CHECK(call) do { VkResult r_ = (call); if (r_ != VK_SUCCESS) { \
    dfxr_log("%s: %d", #call, (int)r_); return -1; } } while (0)

/* ---- state -------------------------------------------------------------- */

static XrInstance s_Inst;
static XrSystemId s_Sys;
static XrSession s_Session;
static XrSpace s_Space;
static XrSwapchain s_Chain;
static XrSessionState s_State = XR_SESSION_STATE_UNKNOWN;
static bool s_Running, s_Quit;
static int s_W, s_H;
static VkFormat s_ChainFormat;
static uint32_t s_ChainCount;
static VkImage s_ChainImages[8];

static PFN_xrGetVulkanInstanceExtensionsKHR p_InstExt;
static PFN_xrGetVulkanDeviceExtensionsKHR p_DevExt;
static PFN_xrGetVulkanGraphicsRequirementsKHR p_GfxReq;
static PFN_xrGetVulkanGraphicsDeviceKHR p_GfxDev;

static DfxrInteropDevice *s_Interop;
static VkInstance s_VkInst;
static VkPhysicalDevice s_VkPhys;
static VkDevice s_VkDev;
static VkQueue s_Queue;
static uint32_t s_QueueIndex, s_QueueFamily;
static VkCommandPool s_Pool;
static VkCommandBuffer s_Cmd;
static VkFence s_Fence;
static VkImage s_Mid;               /* the UNORM image between blit and copy */
static VkDeviceMemory s_MidMem;
static uint64_t s_Frames;

/* ---- what DXVK's OpenXR provider calls (DXVK_OPENXR_LIBRARY) ------------ */

extern "C" __attribute__((visibility("default")))
int __wineopenxr_GetVulkanInstanceExtensions(uint32_t cap, uint32_t *len, char *buf)
{
    XrResult r = p_InstExt ? p_InstExt(s_Inst, s_Sys, cap, len, buf) : XR_ERROR_FUNCTION_UNSUPPORTED;
    if (buf) dfxr_log("Vulkan instance extensions for OpenXR: %s (%d)", buf, (int)r);
    return XR_SUCCEEDED(r) ? 0 : -1;
}

extern "C" __attribute__((visibility("default")))
int __wineopenxr_GetVulkanDeviceExtensions(uint32_t cap, uint32_t *len, char *buf)
{
    XrResult r = p_DevExt ? p_DevExt(s_Inst, s_Sys, cap, len, buf) : XR_ERROR_FUNCTION_UNSUPPORTED;
    if (buf) dfxr_log("Vulkan device extensions for OpenXR: %s (%d)", buf, (int)r);
    return XR_SUCCEEDED(r) ? 0 : -1;
}

/* ---- init --------------------------------------------------------------- */

template <typename F> static void xr_proc(const char *name, F *fn)
{
    xrGetInstanceProcAddr(s_Inst, name, (PFN_xrVoidFunction *)fn);
    if (!*fn) dfxr_log("no %s", name);
}

extern "C" int dfxr_init(void *vm, void *activity, const char *lib, const char *logdir)
{
    if (logdir && !s_Log) {
        char path[512];
        snprintf(path, sizeof path, "%s/dfxr.log", logdir);
        s_Log = fopen(path, "w");
    }
    dfxr_log("dfxr: init (%d-bit)", (int)sizeof(void *) * 8);

    PFN_xrInitializeLoaderKHR initLoader = NULL;
    xrGetInstanceProcAddr(XR_NULL_HANDLE, "xrInitializeLoaderKHR", (PFN_xrVoidFunction *)&initLoader);
    if (!initLoader) { dfxr_log("no xrInitializeLoaderKHR"); return -1; }
    XrLoaderInitInfoAndroidKHR li = { XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR };
    li.applicationVM = vm;
    li.applicationContext = activity;
    XR_CHECK(initLoader((XrLoaderInitInfoBaseHeaderKHR *)&li));

    const char *ext[] = { XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME,
                          XR_KHR_VULKAN_ENABLE_EXTENSION_NAME };
    XrInstanceCreateInfoAndroidKHR ai = { XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR };
    ai.applicationVM = vm;
    ai.applicationActivity = activity;
    XrInstanceCreateInfo ci = { XR_TYPE_INSTANCE_CREATE_INFO };
    ci.next = &ai;
    strcpy(ci.applicationInfo.applicationName, "dfsrc");
    strcpy(ci.applicationInfo.engineName, "dfsrc");
    ci.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
    ci.enabledExtensionCount = 2;
    ci.enabledExtensionNames = ext;
    XR_CHECK(xrCreateInstance(&ci, &s_Inst));

    XrInstanceProperties ip = { XR_TYPE_INSTANCE_PROPERTIES };
    xrGetInstanceProperties(s_Inst, &ip);
    dfxr_log("runtime %s %u.%u.%u", ip.runtimeName, XR_VERSION_MAJOR(ip.runtimeVersion),
             XR_VERSION_MINOR(ip.runtimeVersion), XR_VERSION_PATCH(ip.runtimeVersion));

    XrSystemGetInfo gi = { XR_TYPE_SYSTEM_GET_INFO };
    gi.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    XR_CHECK(xrGetSystem(s_Inst, &gi, &s_Sys));

    xr_proc("xrGetVulkanInstanceExtensionsKHR", &p_InstExt);
    xr_proc("xrGetVulkanDeviceExtensionsKHR", &p_DevExt);
    xr_proc("xrGetVulkanGraphicsRequirementsKHR", &p_GfxReq);
    xr_proc("xrGetVulkanGraphicsDeviceKHR", &p_GfxDev);
    if (!p_InstExt || !p_DevExt || !p_GfxReq || !p_GfxDev) return -1;

    setenv("DXVK_OPENXR_LIBRARY", lib, 1);
    return 0;
}

/* ---- attach: the session on DXVK's device -------------------------------- */

static int find_memory(uint32_t bits, VkMemoryPropertyFlags want)
{
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(s_VkPhys, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return (int)i;
    return -1;
}

static VkFormat unorm_of(VkFormat f)
{
    switch (f) {
    case VK_FORMAT_R8G8B8A8_SRGB: return VK_FORMAT_R8G8B8A8_UNORM;
    case VK_FORMAT_B8G8R8A8_SRGB: return VK_FORMAT_B8G8R8A8_UNORM;
    default: return f;
    }
}

extern "C" int dfxr_attach(void *device, int width, int height)
{
    IUnknown *dev = (IUnknown *)device;
    if (FAILED(dev->QueryInterface(DFXR_IID_InteropDevice, (void **)&s_Interop))) {
        dfxr_log("the device has no Vulkan interop (DXVK patch missing?)");
        return -1;
    }
    s_Interop->GetVulkanHandles(&s_VkInst, &s_VkPhys, &s_VkDev);
    s_Interop->GetSubmissionQueue(&s_Queue, &s_QueueIndex, &s_QueueFamily);
    dfxr_log("DXVK: instance %p, physical device %p, device %p, queue family %u index %u",
             (void *)s_VkInst, (void *)s_VkPhys, (void *)s_VkDev, s_QueueFamily, s_QueueIndex);

    {
        /* the limits DXVK's fixed-function shaders and their vertex
           input lean on */
        VkPhysicalDeviceProperties pp;
        vkGetPhysicalDeviceProperties(s_VkPhys, &pp);
        const VkPhysicalDeviceLimits &l = pp.limits;
        dfxr_log("limits: vertex input attributes %u, bindings %u, attribute offset %u, "
                 "binding stride %u, vertex output components %u, fragment input components %u",
                 l.maxVertexInputAttributes, l.maxVertexInputBindings,
                 l.maxVertexInputAttributeOffset, l.maxVertexInputBindingStride,
                 l.maxVertexOutputComponents, l.maxFragmentInputComponents);
        dfxr_log("limits: clip distances %u, cull distances %u, combined %u, push constants %u, "
                 "bound descriptor sets %u, per-stage samplers %u, uniform buffers %u",
                 l.maxClipDistances, l.maxCullDistances, l.maxCombinedClipAndCullDistances,
                 l.maxPushConstantsSize, l.maxBoundDescriptorSets,
                 l.maxPerStageDescriptorSamplers, l.maxPerStageDescriptorUniformBuffers);
    }

    XrGraphicsRequirementsVulkanKHR req = { XR_TYPE_GRAPHICS_REQUIREMENTS_VULKAN_KHR };
    XR_CHECK(p_GfxReq(s_Inst, s_Sys, &req));
    dfxr_log("OpenXR's Vulkan: min %u.%u, max tested %u.%u",
             XR_VERSION_MAJOR(req.minApiVersionSupported), XR_VERSION_MINOR(req.minApiVersionSupported),
             XR_VERSION_MAJOR(req.maxApiVersionSupported), XR_VERSION_MINOR(req.maxApiVersionSupported));
    /* The spec wants this asked before the session; a failure here is
       logged, and the session is tried on DXVK's GPU (the Quest has one) */
    VkPhysicalDevice want = VK_NULL_HANDLE;
    XrResult gr = p_GfxDev(s_Inst, s_Sys, s_VkInst, &want);
    if (XR_FAILED(gr))
        dfxr_log("xrGetVulkanGraphicsDeviceKHR: %d; trying DXVK's GPU", (int)gr);
    else
        dfxr_log("OpenXR wants physical device %p%s", (void *)want,
                 want == s_VkPhys ? " (DXVK's)" : " (NOT DXVK's)");

    XrGraphicsBindingVulkanKHR gb = { XR_TYPE_GRAPHICS_BINDING_VULKAN_KHR };
    gb.instance = s_VkInst;
    gb.physicalDevice = s_VkPhys;
    gb.device = s_VkDev;
    gb.queueFamilyIndex = s_QueueFamily;
    gb.queueIndex = s_QueueIndex;
    XrSessionCreateInfo sci = { XR_TYPE_SESSION_CREATE_INFO };
    sci.next = &gb;
    sci.systemId = s_Sys;
    XR_CHECK(xrCreateSession(s_Inst, &sci, &s_Session));

    XrReferenceSpaceCreateInfo rs = { XR_TYPE_REFERENCE_SPACE_CREATE_INFO };
    rs.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
    rs.poseInReferenceSpace.orientation.w = 1;
    XR_CHECK(xrCreateReferenceSpace(s_Session, &rs, &s_Space));

    /* the screen's swapchain: an sRGB RGBA8 format */
    /* (the whole list: a short buffer gets XR_ERROR_SIZE_INSUFFICIENT and
       nothing in it; the Quest 3 offers 70) */
    uint32_t n = 0;
    XR_CHECK(xrEnumerateSwapchainFormats(s_Session, 0, &n, NULL));
    int64_t *fmts = (int64_t *)calloc(n ? n : 1, sizeof *fmts);
    XR_CHECK(xrEnumerateSwapchainFormats(s_Session, n, &n, fmts));
    char list[1024] = "";
    for (uint32_t i = 0; i < n; i++) {
        size_t l = strlen(list);
        snprintf(list + l, sizeof list - l, "%s%lld", i ? " " : "", (long long)fmts[i]);
    }
    dfxr_log("%u swapchain formats: %s", n, list);
    /* sRGB first (the game's pixels are sRGB-encoded), then plain RGBA8 */
    static const VkFormat pref[] = { VK_FORMAT_R8G8B8A8_SRGB, VK_FORMAT_B8G8R8A8_SRGB,
                                     VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_B8G8R8A8_UNORM };
    s_ChainFormat = VK_FORMAT_UNDEFINED;
    for (size_t p = 0; p < sizeof pref / sizeof pref[0] && !s_ChainFormat; p++)
        for (uint32_t i = 0; i < n; i++)
            if (fmts[i] == pref[p]) { s_ChainFormat = pref[p]; break; }
    free(fmts);
    dfxr_log("the screen's format: %d", (int)s_ChainFormat);
    if (!s_ChainFormat) return -1;

    s_W = width;
    s_H = height;
    XrSwapchainCreateInfo sc = { XR_TYPE_SWAPCHAIN_CREATE_INFO };
    sc.usageFlags = XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT | XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;
    sc.format = s_ChainFormat;
    sc.sampleCount = 1;
    sc.width = s_W;
    sc.height = s_H;
    sc.faceCount = 1;
    sc.arraySize = 1;
    sc.mipCount = 1;
    XR_CHECK(xrCreateSwapchain(s_Session, &sc, &s_Chain));
    XrSwapchainImageVulkanKHR imgs[8];
    for (int i = 0; i < 8; i++) { imgs[i] = {}; imgs[i].type = XR_TYPE_SWAPCHAIN_IMAGE_VULKAN_KHR; }
    XR_CHECK(xrEnumerateSwapchainImages(s_Chain, 8, &s_ChainCount,
                                        (XrSwapchainImageBaseHeader *)imgs));
    for (uint32_t i = 0; i < s_ChainCount; i++) s_ChainImages[i] = imgs[i].image;
    dfxr_log("screen %dx%d, %u images", s_W, s_H, s_ChainCount);

    /* our command buffer, fence and the UNORM image in between */
    VkCommandPoolCreateInfo pci = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pci.queueFamilyIndex = s_QueueFamily;
    VK_CHECK(vkCreateCommandPool(s_VkDev, &pci, NULL, &s_Pool));
    VkCommandBufferAllocateInfo cai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    cai.commandPool = s_Pool;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 1;
    VK_CHECK(vkAllocateCommandBuffers(s_VkDev, &cai, &s_Cmd));
    VkFenceCreateInfo fci = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    VK_CHECK(vkCreateFence(s_VkDev, &fci, NULL, &s_Fence));

    VkImageCreateInfo ic = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
    ic.imageType = VK_IMAGE_TYPE_2D;
    ic.format = unorm_of(s_ChainFormat);
    ic.extent = { (uint32_t)s_W, (uint32_t)s_H, 1 };
    ic.mipLevels = 1;
    ic.arrayLayers = 1;
    ic.samples = VK_SAMPLE_COUNT_1_BIT;
    ic.tiling = VK_IMAGE_TILING_OPTIMAL;
    ic.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    VK_CHECK(vkCreateImage(s_VkDev, &ic, NULL, &s_Mid));
    VkMemoryRequirements mr;
    vkGetImageMemoryRequirements(s_VkDev, s_Mid, &mr);
    VkMemoryAllocateInfo mai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    mai.allocationSize = mr.size;
    int mt = find_memory(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (mt < 0) { dfxr_log("no device-local memory for the screen image"); return -1; }
    mai.memoryTypeIndex = (uint32_t)mt;
    VK_CHECK(vkAllocateMemory(s_VkDev, &mai, NULL, &s_MidMem));
    VK_CHECK(vkBindImageMemory(s_VkDev, s_Mid, s_MidMem, 0));
    return 0;
}

/* ---- each frame ----------------------------------------------------------- */

static void poll_events(void)
{
    XrEventDataBuffer ev = { XR_TYPE_EVENT_DATA_BUFFER };
    while (xrPollEvent(s_Inst, &ev) == XR_SUCCESS) {
        if (ev.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
            XrEventDataSessionStateChanged *sc = (XrEventDataSessionStateChanged *)&ev;
            s_State = sc->state;
            dfxr_log("session state %d", (int)s_State);
            if (s_State == XR_SESSION_STATE_READY && !s_Running) {
                XrSessionBeginInfo bi = { XR_TYPE_SESSION_BEGIN_INFO };
                bi.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                XrResult r = xrBeginSession(s_Session, &bi);
                dfxr_log("xrBeginSession: %d", (int)r);
                s_Running = XR_SUCCEEDED(r);
            } else if (s_State == XR_SESSION_STATE_STOPPING && s_Running) {
                xrEndSession(s_Session);
                s_Running = false;
            } else if (s_State == XR_SESSION_STATE_EXITING || s_State == XR_SESSION_STATE_LOSS_PENDING) {
                s_Quit = true;
            }
        } else if (ev.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING) {
            s_Quit = true;
        }
        ev = { XR_TYPE_EVENT_DATA_BUFFER };
    }
}

static void barrier(VkImage img, VkImageLayout from, VkImageLayout to,
                    VkAccessFlags srcAccess, VkAccessFlags dstAccess)
{
    VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
    b.srcAccessMask = srcAccess;
    b.dstAccessMask = dstAccess;
    b.oldLayout = from;
    b.newLayout = to;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = img;
    b.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    vkCmdPipelineBarrier(s_Cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                         VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, NULL, 0, NULL, 1, &b);
}

/* surface -> s_Mid (blit) -> swapchain image (copy) */
static int copy_to_screen(IUnknown *surface, VkImage dst)
{
    DfxrInteropTexture *tex = NULL;
    if (FAILED(surface->QueryInterface(DFXR_IID_InteropTexture, (void **)&tex))) {
        dfxr_log("the surface has no Vulkan interop");
        return -1;
    }
    VkImage src;
    VkImageLayout layout;
    VkImageCreateInfo info = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
    tex->GetVulkanImageInfo(&src, &layout, &info);
    tex->Release();
    if (s_Frames == 0)
        dfxr_log("surface: %ux%u, format %d, layout %d, samples %d", info.extent.width,
                 info.extent.height, (int)info.format, (int)layout, (int)info.samples);

    s_Interop->FlushRenderingCommands();

    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkResetCommandBuffer(s_Cmd, 0);
    vkBeginCommandBuffer(s_Cmd, &bi);
    barrier(src, layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            VK_ACCESS_MEMORY_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT);
    barrier(s_Mid, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            0, VK_ACCESS_TRANSFER_WRITE_BIT);
    VkImageBlit blit = {};
    blit.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
    blit.srcOffsets[1] = { (int32_t)info.extent.width, (int32_t)info.extent.height, 1 };
    blit.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
    blit.dstOffsets[1] = { s_W, s_H, 1 };
    vkCmdBlitImage(s_Cmd, src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, s_Mid,
                   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
    barrier(src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout,
            VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT);
    barrier(s_Mid, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT);
    barrier(dst, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            0, VK_ACCESS_TRANSFER_WRITE_BIT);
    VkImageCopy copy = {};
    copy.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
    copy.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
    copy.extent = { (uint32_t)s_W, (uint32_t)s_H, 1 };
    vkCmdCopyImage(s_Cmd, s_Mid, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst,
                   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
    /* OpenXR takes the image back as a color attachment */
    barrier(dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_COLOR_ATTACHMENT_READ_BIT);
    vkEndCommandBuffer(s_Cmd);

    VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO };
    si.commandBufferCount = 1;
    si.pCommandBuffers = &s_Cmd;
    s_Interop->LockSubmissionQueue();
    VkResult r = vkQueueSubmit(s_Queue, 1, &si, s_Fence);
    s_Interop->ReleaseSubmissionQueue();
    if (r != VK_SUCCESS) { dfxr_log("vkQueueSubmit: %d", (int)r); return -1; }
    vkWaitForFences(s_VkDev, 1, &s_Fence, VK_TRUE, UINT64_MAX);
    vkResetFences(s_VkDev, 1, &s_Fence);
    return 0;
}

extern "C" int dfxr_frame(void *surface)
{
    poll_events();
    if (s_Quit) return 1;
    if (!s_Running) return 0;

    XrFrameWaitInfo wi = { XR_TYPE_FRAME_WAIT_INFO };
    XrFrameState fs = { XR_TYPE_FRAME_STATE };
    if (XR_FAILED(xrWaitFrame(s_Session, &wi, &fs))) return 0;
    XrFrameBeginInfo fbi = { XR_TYPE_FRAME_BEGIN_INFO };
    xrBeginFrame(s_Session, &fbi);

    XrCompositionLayerQuad quad = { XR_TYPE_COMPOSITION_LAYER_QUAD };
    const XrCompositionLayerBaseHeader *layers[1];
    uint32_t nlayers = 0;
    if (fs.shouldRender) {
        uint32_t idx;
        XrSwapchainImageAcquireInfo ai = { XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO };
        XrSwapchainImageWaitInfo swi = { XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO };
        swi.timeout = XR_INFINITE_DURATION;
        XrSwapchainImageReleaseInfo ri = { XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO };
        if (XR_SUCCEEDED(xrAcquireSwapchainImage(s_Chain, &ai, &idx)) &&
            XR_SUCCEEDED(xrWaitSwapchainImage(s_Chain, &swi))) {
            int ok = copy_to_screen((IUnknown *)surface, s_ChainImages[idx]) == 0;
            xrReleaseSwapchainImage(s_Chain, &ri);
            if (ok) {
                quad.space = s_Space;
                quad.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
                quad.subImage.swapchain = s_Chain;
                quad.subImage.imageRect = { { 0, 0 }, { s_W, s_H } };
                quad.pose.orientation.w = 1;
                quad.pose.position = { 0.0f, 0.0f, -2.0f };
                quad.size = { 2.4f, 2.4f * s_H / s_W };
                layers[nlayers++] = (XrCompositionLayerBaseHeader *)&quad;
            }
        }
    }
    XrFrameEndInfo fe = { XR_TYPE_FRAME_END_INFO };
    fe.displayTime = fs.predictedDisplayTime;
    fe.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    fe.layerCount = nlayers;
    fe.layers = layers;
    XrResult r = xrEndFrame(s_Session, &fe);
    if (XR_FAILED(r) || s_Frames % 600 == 0)
        dfxr_log("frame %llu: xrEndFrame %d, layers %u", (unsigned long long)s_Frames, (int)r, nlayers);
    s_Frames++;
    return 0;
}

extern "C" void dfxr_shutdown(void)
{
    if (s_VkDev) vkDeviceWaitIdle(s_VkDev);
    if (s_Mid) vkDestroyImage(s_VkDev, s_Mid, NULL);
    if (s_MidMem) vkFreeMemory(s_VkDev, s_MidMem, NULL);
    if (s_Fence) vkDestroyFence(s_VkDev, s_Fence, NULL);
    if (s_Pool) vkDestroyCommandPool(s_VkDev, s_Pool, NULL);
    if (s_Chain) xrDestroySwapchain(s_Chain);
    if (s_Space) xrDestroySpace(s_Space);
    if (s_Session) xrDestroySession(s_Session);
    if (s_Interop) s_Interop->Release();
    if (s_Inst) xrDestroyInstance(s_Inst);
    dfxr_log("dfxr: shut down after %llu frames", (unsigned long long)s_Frames);
    if (s_Log) fclose(s_Log);
    s_Log = NULL;
}
