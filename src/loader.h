#ifndef PPLOADER_H
#define PPLOADER_H

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

int installHooks();
int uninstallHooks();

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // PPLOADER_H
