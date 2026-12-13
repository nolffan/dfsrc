/* process.h -- Linux: MSVC's process functions (implemented in
 * src/platform/linux/, docs/PORTING.md). */
#ifndef DFSRC_LINUX_PROCESS_H
#define DFSRC_LINUX_PROCESS_H
#include <stdint.h>
#include <unistd.h>
#ifdef __cplusplus
extern "C" {
#endif
uintptr_t _beginthread(void (*fn)(void *), unsigned stack, void *arg);
void _endthread(void);
#define _getpid getpid
#ifdef __cplusplus
}
#endif
#endif
