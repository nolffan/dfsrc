/*
 * dfprobe: reads what the headset offers the port, and writes a report.
 *
 *   - the process: ABI, pointer size, CPU features;
 *   - Vulkan: every feature and extension DXVK (ext/dxvk, 167f9de) requires,
 *     and the texture formats the game uses;
 *   - OpenXR: the runtime, its extensions, the HMD's views, and the Vulkan
 *     versions it accepts (XR_KHR_vulkan_enable2).
 *
 * The report goes to logcat (tag "dfprobe") and to
 * /sdcard/Android/data/<package>/files/probe.txt. The activity then closes.
 */
#include <android/log.h>
#include <android_native_app_glue.h>
#include <dlfcn.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/auxv.h>
#include <vulkan/vulkan.h>

#define XR_USE_PLATFORM_ANDROID
#define XR_USE_GRAPHICS_API_VULKAN
#include <jni.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

static FILE *s_Out;
static int s_Missing;

static void say(const char *fmt, ...)
{
    char line[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    __android_log_print(ANDROID_LOG_INFO, "dfprobe", "%s", line);
    if (s_Out) { fputs(line, s_Out); fputc('\n', s_Out); }
}

/* "ok" or "MISSING", counting what DXVK needs and lacks */
static const char *need(int have)
{
    if (!have) s_Missing++;
    return have ? "ok" : "MISSING";
}

static void probe_cpu(void)
{
    say("== process");
    say("pointer size %d, %s", (int)sizeof(void *),
#if defined(__aarch64__)
        "arm64-v8a"
#elif defined(__arm__)
        "armeabi-v7a"
#else
        "other"
#endif
    );
#if defined(__arm__)
    {
        unsigned long hw = getauxval(AT_HWCAP);
        /* bits of the 32-bit ARM HWCAP (asm/hwcap.h) */
        say("hwcap 0x%lx: neon %d vfpv4 %d idiva %d idivt %d", hw,
            !!(hw & (1 << 12)), !!(hw & (1 << 16)), !!(hw & (1 << 17)),
            !!(hw & (1 << 18)));
    }
#endif
}

/* ---- Vulkan ------------------------------------------------------------- */

static int has_ext(const VkExtensionProperties *e, uint32_t n, const char *name)
{
    for (uint32_t i = 0; i < n; i++)
        if (!strcmp(e[i].extensionName, name)) return 1;
    return 0;
}

static void probe_formats(VkPhysicalDevice pd)
{
    static const struct { VkFormat f; const char *name; } fmts[] = {
        { VK_FORMAT_BC1_RGBA_UNORM_BLOCK, "BC1 (DXT1)" },
        { VK_FORMAT_BC2_UNORM_BLOCK, "BC2 (DXT2/3)" },
        { VK_FORMAT_BC3_UNORM_BLOCK, "BC3 (DXT4/5)" },
        { VK_FORMAT_B8G8R8A8_UNORM, "B8G8R8A8 (A8R8G8B8)" },
        { VK_FORMAT_B5G6R5_UNORM_PACK16, "B5G6R5 (R5G6B5)" },
        { VK_FORMAT_R5G6B5_UNORM_PACK16, "R5G6B5" },
        { VK_FORMAT_B5G5R5A1_UNORM_PACK16, "B5G5R5A1 (A1R5G5B5 swizzled)" },
        { VK_FORMAT_A1R5G5B5_UNORM_PACK16, "A1R5G5B5" },
        { VK_FORMAT_B4G4R4A4_UNORM_PACK16, "B4G4R4A4 (A4R4G4B4 swizzled)" },
        { VK_FORMAT_A4R4G4B4_UNORM_PACK16, "A4R4G4B4 (VK_EXT_4444_formats)" },
        { VK_FORMAT_R8_UNORM, "R8 (L8, A8)" },
        { VK_FORMAT_R8G8_UNORM, "R8G8 (A8L8)" },
        { VK_FORMAT_R8G8_SNORM, "R8G8 SNORM (V8U8)" },
        { VK_FORMAT_D16_UNORM, "D16" },
        { VK_FORMAT_D24_UNORM_S8_UINT, "D24S8" },
        { VK_FORMAT_D32_SFLOAT_S8_UINT, "D32S8" },
        { VK_FORMAT_X8_D24_UNORM_PACK32, "X8D24" },
    };
    say("== texture formats (optimal tiling: sample / render or depth / blit)");
    for (size_t i = 0; i < sizeof fmts / sizeof fmts[0]; i++) {
        VkFormatProperties p;
        vkGetPhysicalDeviceFormatProperties(pd, fmts[i].f, &p);
        VkFormatFeatureFlags o = p.optimalTilingFeatures;
        say("%-32s %s / %s / %s", fmts[i].name,
            (o & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) ? "yes" : "no",
            (o & (VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT |
                  VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)) ? "yes" : "no",
            (o & VK_FORMAT_FEATURE_BLIT_SRC_BIT) ? "yes" : "no");
    }
}

static void probe_device(VkPhysicalDevice pd)
{
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(pd, &props);
    say("== Vulkan device: %s", props.deviceName);
    say("api %u.%u.%u, driver 0x%x, vendor 0x%x, device 0x%x",
        VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion),
        VK_API_VERSION_PATCH(props.apiVersion), props.driverVersion,
        props.vendorID, props.deviceID);
    say("Vulkan 1.3: %s", need(props.apiVersion >= VK_API_VERSION_1_3));

    uint32_t n = 0;
    vkEnumerateDeviceExtensionProperties(pd, NULL, &n, NULL);
    VkExtensionProperties *ext = calloc(n ? n : 1, sizeof *ext);
    vkEnumerateDeviceExtensionProperties(pd, NULL, &n, ext);

    int robust2 = has_ext(ext, n, VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);
    int maint5 = has_ext(ext, n, VK_KHR_MAINTENANCE_5_EXTENSION_NAME);
    int maint6 = has_ext(ext, n, VK_KHR_MAINTENANCE_6_EXTENSION_NAME);
    int clip = has_ext(ext, n, VK_EXT_DEPTH_CLIP_ENABLE_EXTENSION_NAME);
    int xfb = has_ext(ext, n, VK_EXT_TRANSFORM_FEEDBACK_EXTENSION_NAME);

    /* features, chaining only the structs of extensions that are present */
    VkPhysicalDeviceVulkan11Features v11 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES };
    VkPhysicalDeviceVulkan12Features v12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES };
    VkPhysicalDeviceVulkan13Features v13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
    VkPhysicalDeviceRobustness2FeaturesEXT r2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT };
    VkPhysicalDeviceMaintenance5FeaturesKHR m5 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_5_FEATURES_KHR };
    VkPhysicalDeviceMaintenance6FeaturesKHR m6 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_6_FEATURES_KHR };
    VkPhysicalDeviceDepthClipEnableFeaturesEXT dc = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_ENABLE_FEATURES_EXT };
    VkPhysicalDeviceTransformFeedbackFeaturesEXT tf = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT };
    VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
    void **tail = &f2.pNext;
#define CHAIN(s) do { *tail = &(s); tail = &(s).pNext; } while (0)
    CHAIN(v11); CHAIN(v12);
    if (props.apiVersion >= VK_API_VERSION_1_3) CHAIN(v13);
    if (robust2) CHAIN(r2);
    if (maint5) CHAIN(m5);
    if (maint6) CHAIN(m6);
    if (clip) CHAIN(dc);
    if (xfb) CHAIN(tf);
#undef CHAIN
    vkGetPhysicalDeviceFeatures2(pd, &f2);
    VkPhysicalDeviceFeatures *c = &f2.features;

    say("== features DXVK requires");
#define F(s, name) say("%-50s %s", #s "." #name, need((s).name))
    F(*c, depthBiasClamp); F(*c, depthClamp); F(*c, dualSrcBlend);
    F(*c, fillModeNonSolid); F(*c, fragmentStoresAndAtomics); F(*c, fullDrawIndexUint32);
    F(*c, geometryShader); F(*c, imageCubeArray); F(*c, independentBlend);
    F(*c, multiDrawIndirect); F(*c, multiViewport); F(*c, occlusionQueryPrecise);
    F(*c, robustBufferAccess); F(*c, sampleRateShading); F(*c, samplerAnisotropy);
    F(*c, shaderClipDistance); F(*c, shaderCullDistance); F(*c, shaderImageGatherExtended);
    F(*c, shaderInt16); F(*c, shaderInt64); F(*c, shaderSampledImageArrayDynamicIndexing);
    F(*c, textureCompressionBC);
    F(v11, shaderDrawParameters); F(v11, storageBuffer16BitAccess);
    F(v12, bufferDeviceAddress); F(v12, descriptorIndexing); F(v12, storageBuffer8BitAccess);
    F(v12, descriptorBindingSampledImageUpdateAfterBind);
    F(v12, descriptorBindingUpdateUnusedWhilePending);
    F(v12, descriptorBindingPartiallyBound); F(v12, hostQueryReset);
    F(v12, runtimeDescriptorArray); F(v12, samplerMirrorClampToEdge);
    F(v12, scalarBlockLayout); F(v12, shaderInt8); F(v12, timelineSemaphore);
    F(v12, uniformBufferStandardLayout); F(v12, vulkanMemoryModel);
    F(v13, inlineUniformBlock); F(v13, computeFullSubgroups); F(v13, dynamicRendering);
    F(v13, maintenance4); F(v13, shaderDemoteToHelperInvocation);
    F(v13, shaderZeroInitializeWorkgroupMemory); F(v13, subgroupSizeControl);
    F(v13, synchronization2);
#undef F
    say("== extensions DXVK requires");
    say("%-50s %s", "VK_EXT_depth_clip_enable", need(clip && dc.depthClipEnable));
    say("%-50s %s", "VK_EXT_robustness2.robustBufferAccess2", need(robust2 && r2.robustBufferAccess2));
    say("%-50s %s", "VK_EXT_robustness2.nullDescriptor", need(robust2 && r2.nullDescriptor));
    say("%-50s %s", "VK_KHR_load_store_op_none",
        need(has_ext(ext, n, VK_KHR_LOAD_STORE_OP_NONE_EXTENSION_NAME)));
    say("%-50s %s", "  (VK_EXT_load_store_op_none, the same op)",
        has_ext(ext, n, VK_EXT_LOAD_STORE_OP_NONE_EXTENSION_NAME) ? "present" : "absent");
    say("%-50s %s", "VK_KHR_maintenance5", need(maint5 && m5.maintenance5));
    say("%-50s %s", "VK_KHR_maintenance6", need(maint6 && m6.maintenance6));
    say("%-50s %s", "VK_KHR_swapchain (OpenXR replaces it)",
        has_ext(ext, n, VK_KHR_SWAPCHAIN_EXTENSION_NAME) ? "present" : "absent");
    say("%-50s %s", "VK_EXT_transform_feedback (optional)",
        xfb && tf.transformFeedback ? "present" : "absent");
    say("DXVK requirements missing: %d", s_Missing);

    probe_formats(pd);

    say("== limits");
    say("maxImageDimension2D %u, maxSamplerAnisotropy %.0f, maxPushConstantsSize %u",
        props.limits.maxImageDimension2D, props.limits.maxSamplerAnisotropy,
        props.limits.maxPushConstantsSize);

    say("== all %u device extensions", n);
    for (uint32_t i = 0; i < n; i++) say("  %s %u", ext[i].extensionName, ext[i].specVersion);
    free(ext);
}

static void probe_vulkan(void)
{
    VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO };
    app.pApplicationName = "dfprobe";
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ci = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
    ci.pApplicationInfo = &app;
    VkInstance inst;
    VkResult r = vkCreateInstance(&ci, NULL, &inst);
    if (r != VK_SUCCESS) { say("vkCreateInstance failed: %d", r); return; }
    uint32_t n = 0;
    vkEnumeratePhysicalDevices(inst, &n, NULL);
    VkPhysicalDevice pd[4];
    if (n > 4) n = 4;
    vkEnumeratePhysicalDevices(inst, &n, pd);
    for (uint32_t i = 0; i < n; i++) probe_device(pd[i]);
    vkDestroyInstance(inst, NULL);
}

/* ---- OpenXR ------------------------------------------------------------- */

static void probe_openxr(struct android_app *a)
{
    say("== OpenXR");
    PFN_xrInitializeLoaderKHR init = NULL;
    xrGetInstanceProcAddr(XR_NULL_HANDLE, "xrInitializeLoaderKHR", (PFN_xrVoidFunction *)&init);
    if (!init) { say("no xrInitializeLoaderKHR"); return; }
    XrLoaderInitInfoAndroidKHR li = { XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR };
    li.applicationVM = a->activity->vm;
    li.applicationContext = a->activity->clazz;
    XrResult r = init((XrLoaderInitInfoBaseHeaderKHR *)&li);
    say("xrInitializeLoaderKHR: %d", r);

    uint32_t n = 0;
    r = xrEnumerateInstanceExtensionProperties(NULL, 0, &n, NULL);
    if (XR_FAILED(r)) { say("xrEnumerateInstanceExtensionProperties: %d (no runtime for this ABI?)", r); return; }
    XrExtensionProperties *ext = calloc(n ? n : 1, sizeof *ext);
    for (uint32_t i = 0; i < n; i++) ext[i].type = XR_TYPE_EXTENSION_PROPERTIES;
    xrEnumerateInstanceExtensionProperties(NULL, n, &n, ext);
    int vk2 = 0, andr = 0;
    say("%u instance extensions:", n);
    for (uint32_t i = 0; i < n; i++) {
        say("  %s %u", ext[i].extensionName, ext[i].extensionVersion);
        if (!strcmp(ext[i].extensionName, XR_KHR_VULKAN_ENABLE2_EXTENSION_NAME)) vk2 = 1;
        if (!strcmp(ext[i].extensionName, XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME)) andr = 1;
    }
    free(ext);

    const char *want[2];
    uint32_t nwant = 0;
    if (andr) want[nwant++] = XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME;
    if (vk2) want[nwant++] = XR_KHR_VULKAN_ENABLE2_EXTENSION_NAME;
    XrInstanceCreateInfoAndroidKHR ai = { XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR };
    ai.applicationVM = a->activity->vm;
    ai.applicationActivity = a->activity->clazz;
    XrInstanceCreateInfo ci = { XR_TYPE_INSTANCE_CREATE_INFO };
    ci.next = andr ? &ai : NULL;
    strcpy(ci.applicationInfo.applicationName, "dfprobe");
    ci.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
    ci.enabledExtensionCount = nwant;
    ci.enabledExtensionNames = want;
    XrInstance inst;
    r = xrCreateInstance(&ci, &inst);
    say("xrCreateInstance: %d", r);
    if (XR_FAILED(r)) return;

    XrInstanceProperties ip = { XR_TYPE_INSTANCE_PROPERTIES };
    xrGetInstanceProperties(inst, &ip);
    say("runtime %s %u.%u.%u", ip.runtimeName, XR_VERSION_MAJOR(ip.runtimeVersion),
        XR_VERSION_MINOR(ip.runtimeVersion), XR_VERSION_PATCH(ip.runtimeVersion));

    XrSystemGetInfo gi = { XR_TYPE_SYSTEM_GET_INFO };
    gi.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    XrSystemId sys;
    r = xrGetSystem(inst, &gi, &sys);
    say("xrGetSystem: %d", r);
    if (XR_SUCCEEDED(r)) {
        XrSystemProperties sp = { XR_TYPE_SYSTEM_PROPERTIES };
        xrGetSystemProperties(inst, sys, &sp);
        say("system %s, max swapchain %ux%u, layers %u", sp.systemName,
            sp.graphicsProperties.maxSwapchainImageWidth,
            sp.graphicsProperties.maxSwapchainImageHeight, sp.graphicsProperties.maxLayerCount);
        uint32_t nv = 0;
        XrViewConfigurationView v[2] = { { XR_TYPE_VIEW_CONFIGURATION_VIEW }, { XR_TYPE_VIEW_CONFIGURATION_VIEW } };
        xrEnumerateViewConfigurationViews(inst, sys, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 2, &nv, v);
        for (uint32_t i = 0; i < nv; i++)
            say("view %u: recommended %ux%u, max %ux%u", i, v[i].recommendedImageRectWidth,
                v[i].recommendedImageRectHeight, v[i].maxImageRectWidth, v[i].maxImageRectHeight);
        if (vk2) {
            PFN_xrGetVulkanGraphicsRequirements2KHR req = NULL;
            xrGetInstanceProcAddr(inst, "xrGetVulkanGraphicsRequirements2KHR", (PFN_xrVoidFunction *)&req);
            XrGraphicsRequirementsVulkan2KHR gr = { XR_TYPE_GRAPHICS_REQUIREMENTS_VULKAN2_KHR };
            if (req && XR_SUCCEEDED(req(inst, sys, &gr)))
                say("Vulkan for OpenXR: min %u.%u, max tested %u.%u",
                    XR_VERSION_MAJOR(gr.minApiVersionSupported), XR_VERSION_MINOR(gr.minApiVersionSupported),
                    XR_VERSION_MAJOR(gr.maxApiVersionSupported), XR_VERSION_MINOR(gr.maxApiVersionSupported));
        }
    }
    xrDestroyInstance(inst);
}

/* ---- the activity ------------------------------------------------------- */

static void run(struct android_app *a)
{
    char path[512];
    snprintf(path, sizeof path, "%s/probe.txt",
             a->activity->externalDataPath ? a->activity->externalDataPath
                                           : a->activity->internalDataPath);
    s_Out = fopen(path, "w");
    say("dfprobe report -> %s", path);
    probe_cpu();
    probe_vulkan();
    probe_openxr(a);
    say("== end");
    if (s_Out) fclose(s_Out);
    s_Out = NULL;
}

void android_main(struct android_app *a)
{
    run(a);
    ANativeActivity_finish(a->activity);
    for (;;) {
        int events;
        struct android_poll_source *src;
        while (ALooper_pollOnce(-1, NULL, &events, (void **)&src) >= 0) {
            if (src) src->process(a, src);
            if (a->destroyRequested) return;
        }
    }
}
