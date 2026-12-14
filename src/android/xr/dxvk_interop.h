/*
 * The two interfaces of DXVK's d3d9 Vulkan interop that dfxr calls, declared
 * for code outside DXVK (DXVK's own declarations, src/d3d9/d3d9_interfaces.h,
 * need DXVK's internal headers). The method order is DXVK's, as of ext/dxvk
 * 167f9de; the IIDs are its own. Our DXVK patch makes D3D8 objects answer
 * QueryInterface for both.
 */
#pragma once
#include <d3d8.h>
#include <vulkan/vulkan.h>

static const GUID DFXR_IID_InteropDevice =
    { 0x2eaa4b89, 0x0107, 0x4bdb, { 0x87, 0xf7, 0x0f, 0x54, 0x1c, 0x49, 0x3c, 0xe0 } };
static const GUID DFXR_IID_InteropTexture =
    { 0xd56344f5, 0x8d35, 0x46fd, { 0x80, 0x6d, 0x94, 0xc3, 0x51, 0xb4, 0x72, 0xc1 } };

struct DfxrInteropTexture : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetVulkanImageInfo(VkImage *pHandle,
        VkImageLayout *pLayout, VkImageCreateInfo *pInfo) = 0;
};

struct DfxrInteropDevice : public IUnknown {
    virtual void STDMETHODCALLTYPE GetVulkanHandles(VkInstance *pInstance,
        VkPhysicalDevice *pPhysDev, VkDevice *pDevice) = 0;
    virtual void STDMETHODCALLTYPE GetSubmissionQueue(VkQueue *pQueue,
        uint32_t *pQueueIndex, uint32_t *pQueueFamilyIndex) = 0;
    virtual void STDMETHODCALLTYPE TransitionTextureLayout(DfxrInteropTexture *pTexture,
        const VkImageSubresourceRange *pSubresources, VkImageLayout OldLayout,
        VkImageLayout NewLayout) = 0;
    virtual void STDMETHODCALLTYPE FlushRenderingCommands() = 0;
    virtual void STDMETHODCALLTYPE LockSubmissionQueue() = 0;
    virtual void STDMETHODCALLTYPE ReleaseSubmissionQueue() = 0;
    virtual void STDMETHODCALLTYPE LockDevice() = 0;
    virtual void STDMETHODCALLTYPE UnlockDevice() = 0;
    /* WaitForResource and CreateImage follow; dfxr does not call them */
};
