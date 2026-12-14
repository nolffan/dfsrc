/*
 * dfxr: the port's OpenXR layer (Quest). It shows a Direct3D 8 surface on a
 * floating screen (an OpenXR quad layer), drawn through DXVK.
 *
 * Order of use:
 *   dfxr_init(vm, activity)   before Direct3DCreate8: starts OpenXR and sets
 *                             DXVK_OPENXR_LIBRARY, so that the Vulkan device
 *                             DXVK makes has the extensions OpenXR needs;
 *   dfxr_attach(device)       after CreateDevice: an OpenXR session on
 *                             DXVK's Vulkan device (its interop interface);
 *   dfxr_frame(surface)       once a frame, after the scene is drawn: copies
 *                             the surface to the screen and hands the frame
 *                             to OpenXR; returns 1 when the app should quit;
 *   dfxr_shutdown()           at the end.
 *
 * The library that holds this code must be the one DXVK_OPENXR_LIBRARY
 * names (dfxr_init's lib argument): it exports the two
 * __wineopenxr_GetVulkan*Extensions functions DXVK's OpenXR provider calls.
 */
#ifndef DFXR_H
#define DFXR_H

#ifdef __cplusplus
extern "C" {
#endif

/* vm: JavaVM *, activity: a global reference to the activity (jobject),
   lib: the soname of the library holding dfxr (as "libmain.so"),
   logdir: where dfxr.log goes (NULL: logcat only) */
int dfxr_init(void *vm, void *activity, const char *lib, const char *logdir);
/* device: IDirect3DDevice8 *; screen: the size of the floating screen's
   image in pixels (the surfaces given to dfxr_frame are scaled to it) */
int dfxr_attach(void *device, int width, int height);
/* surface: IDirect3DSurface8 * (as the back buffer); 1 = quit */
int dfxr_frame(void *surface);
void dfxr_shutdown(void);
/* printf to logcat (tag "dfxr") and dfxr.log */
void dfxr_log(const char *fmt, ...);

#ifdef __cplusplus
}
#endif
#endif
