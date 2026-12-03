#ifdef __cplusplus
#error "This file must be compiled as C, not C++"
#endif

#include "loader.h"

#include <MinHook.h>
#include <stdint.h>
#include <stdio.h>

// Win32 Definition
/**
 * If the FORMAT_MESSAGE_ALLOCATE_BUFFER is not set, the output buffer cannot be
 * larger than 64K bytes.
 *
 * ...What a weird restriction. Microsoft even didn't tell us why there's a
 * limit for FormatMessage function.
 *
 * Ref:
 * https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-formatmessagea
 */
#define MAX_FORMAT_MESSAGE_SIZE 65536

// Log Format
#ifndef MODULE_NAME
#define MODULE_NAME "PPLoader"
#endif

// Function Signature
#if defined(_MSC_VER)
#define PP_FUNC __FUNCSIG__
#elif defined(__GNUC__) || defined(__clang__)
#define PP_FUNC __PRETTY_FUNCTION__
#else
#define PP_FUNC __func__
#endif

#define PP_STR_(x) #x
#define PP_STR(x) PP_STR_(x)

#define PP_FMT_HEAD "[" MODULE_NAME "] [%s] " __FILE__ ":" PP_STR(__LINE__) ": "
#define errprintf(...) fprintf(stderr, __VA_ARGS__)

// Declaration
#define PP_DETOUR(rettype, hookname, ...)                                      \
    static rettype WINAPI PP_##hookname(__VA_ARGS__);                          \
    typedef __typeof__(&hookname) PP_##hookname##_sig_t;                       \
    _Static_assert(                                                            \
        _Generic(&PP_##hookname, PP_##hookname##_sig_t: 1, default: 0),        \
        #hookname " detour signature mismatch")

// File API
PP_DETOUR(HANDLE, CreateFileA, LPCSTR lpFileName, DWORD dwDesiredAccess,
          DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes,
          DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes,
          HANDLE hTemplateFile);
PP_DETOUR(HANDLE, CreateFileW, LPCWSTR lpFileName, DWORD dwDesiredAccess,
          DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes,
          DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes,
          HANDLE hTemplateFile);
PP_DETOUR(HANDLE, CreateFile2, LPCWSTR lpFileName, DWORD dwDesiredAccess,
          DWORD dwShareMode, DWORD dwCreationDisposition,
          LPCREATEFILE2_EXTENDED_PARAMETERS pCreateExParams);
PP_DETOUR(HANDLE, CreateFile3, LPCWSTR lpFileName, DWORD dwDesiredAccess,
          DWORD dwShareMode, DWORD dwCreationDisposition,
          LPCREATEFILE3_EXTENDED_PARAMETERS pCreateExParams);

// Language ID
PP_DETOUR(LANGID, GetSystemDefaultLangID, void);
PP_DETOUR(LANGID, GetUserDefaultLangID, void);

// Locale ID
PP_DETOUR(LCID, GetSystemDefaultLCID, void);
PP_DETOUR(LCID, GetUserDefaultLCID, void);

// Locale Name
PP_DETOUR(int, GetSystemDefaultLocaleName, LPWSTR lpLocaleName,
          int cchLocaleName);
PP_DETOUR(int, GetUserDefaultLocaleName, LPWSTR lpLocaleName,
          int cchLocaleName);

// Locale Info
PP_DETOUR(int, GetLocaleInfoA, LCID Locale, LCTYPE LCType, LPSTR lpLCData,
          int cchData);
PP_DETOUR(int, GetLocaleInfoW, LCID Locale, LCTYPE LCType, LPWSTR lpLCData,
          int cchData);
PP_DETOUR(int, GetLocaleInfoEx, LPCWSTR lpLocaleName, LCTYPE LCType,
          LPWSTR lpLCData, int cchData);

// Codepage
PP_DETOUR(UINT, GetACP, void);

// Trampoline
#define PP_DECLFUNCPTR(rettype, hookname, ...)                                 \
    rettype(WINAPI* hookname##_old)(__VA_ARGS__)
typedef struct TrampolineAddressTable {
    PP_DECLFUNCPTR(HANDLE, CreateFileA, LPCSTR lpFileName,
                   DWORD dwDesiredAccess, DWORD dwShareMode,
                   LPSECURITY_ATTRIBUTES lpSecurityAttributes,
                   DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes,
                   HANDLE hTemplateFile);
    PP_DECLFUNCPTR(HANDLE, CreateFileW, LPCWSTR lpFileName,
                   DWORD dwDesiredAccess, DWORD dwShareMode,
                   LPSECURITY_ATTRIBUTES lpSecurityAttributes,
                   DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes,
                   HANDLE hTemplateFile);
    PP_DECLFUNCPTR(HANDLE, CreateFile2, LPCWSTR lpFileName,
                   DWORD dwDesiredAccess, DWORD dwShareMode,
                   DWORD dwCreationDisposition,
                   LPCREATEFILE2_EXTENDED_PARAMETERS pCreateExParams);
    PP_DECLFUNCPTR(LANGID, GetSystemDefaultLangID, void);
    PP_DECLFUNCPTR(LANGID, GetUserDefaultLangID, void);
    PP_DECLFUNCPTR(LCID, GetSystemDefaultLCID, void);
    PP_DECLFUNCPTR(LCID, GetUserDefaultLCID, void);
    PP_DECLFUNCPTR(int, GetSystemDefaultLocaleName, LPWSTR lpLocaleName,
                   int cchLocaleName);
    PP_DECLFUNCPTR(int, GetUserDefaultLocaleName, LPWSTR lpLocaleName,
                   int cchLocaleName);
    PP_DECLFUNCPTR(int, GetLocaleInfoA, LCID Locale, LCTYPE LCType,
                   LPSTR lpLCData, int cchData);
    PP_DECLFUNCPTR(int, GetLocaleInfoW, LCID Locale, LCTYPE LCType,
                   LPWSTR lpLCData, int cchData);
    PP_DECLFUNCPTR(int, GetLocaleInfoEx, LPCWSTR lpLocaleName, LCTYPE LCType,
                   LPWSTR lpLCData, int cchData);
    PP_DECLFUNCPTR(UINT, GetACP, void);
} TrampolineAddressTable, *PTrampolineAddressTable;

typedef struct Entry {
    LPWSTR DllName;
    LPSTR ProcName;
    LPVOID Detour;
    LPVOID* Trampoline;
} Entry, *PEntry;
#define PP_MAKEENTRY(dll, proc) {L##dll, #proc, &PP_##proc, &(gTAT.proc##_old)}

// Global variable
TrampolineAddressTable gTAT;
const Entry gEntries[] = {PP_MAKEENTRY("kernel32.dll", CreateFileA),
                          PP_MAKEENTRY("kernel32.dll", CreateFileW)};
const intmax_t gEntryCount = sizeof(gEntries) / sizeof(Entry);

static HANDLE WINAPI PP_CreateFileA(LPCSTR lpFileName, DWORD dwDesiredAccess,
                                    DWORD dwShareMode,
                                    LPSECURITY_ATTRIBUTES lpSecurityAttributes,
                                    DWORD dwCreationDisposition,
                                    DWORD dwFlagsAndAttributes,
                                    HANDLE hTemplateFile) {
    LPWSTR lpFileNameW;
    DWORD gle;
    LPSTR errmsg;
    DWORD fma;
    SYSTEMTIME st;

    int len = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, lpFileName, -1,
                                  NULL, 0);
    if (len == 0) {
        gle = GetLastError();

        fma = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM |
                                 FORMAT_MESSAGE_ALLOCATE_BUFFER,
                             NULL, gle, 0, (LPSTR)&errmsg, 0, NULL);
        GetLocalTime(&st);

        if (fma != 0) { // On success
            errprintf(PP_FMT_HEAD "failed to create a UTF-16 string from "
                                  "lpFileName (System Error %d: %s)",
                      gle, errmsg);
            LocalFree(errmsg);
        } else {
            DWORD fmagle = GetLastError();
            if (fmagle != ERROR_MR_MID_NOT_FOUND) {
                errprintf(
                    PP_FMT_HEAD
                    "failed to craete a UTF-16 string from lpFileName (system "
                    "error code: %d, FormatMessageA error code: %d)",
                    gle, fmagle);
            } else {
                errprintf(PP_FMT_HEAD
                          "failed to create a UTF-16 string from lpFileName "
                          "(unknown system error code: %d) ",
                          gle);
            }
        }
    }

    return PP_CreateFileW(lpFileNameW, dwDesiredAccess, dwShareMode,
                          lpSecurityAttributes, dwCreationDisposition,
                          dwFlagsAndAttributes, hTemplateFile);
}

static HANDLE WINAPI PP_CreateFileW(LPCWSTR lpFileName, DWORD dwDesiredAccess,
                                    DWORD dwShareMode,
                                    LPSECURITY_ATTRIBUTES lpSecurityAttributes,
                                    DWORD dwCreationDisposition,
                                    DWORD dwFlagsAndAttributes,
                                    HANDLE hTemplateFile) {}

int installHooks() {
    MH_STATUS status;
    const PEntry end = gEntries + gEntryCount;
    for (PEntry entry = gEntries; entry < end; entry++) {
        status = MH_CreateHookApi(entry->DllName, entry->ProcName,
                                  entry->Detour, entry->Trampoline);
    }
    MH_EnableHook(MH_ALL_HOOKS);
}

int uninstallHooks() {
    MH_STATUS status;
    MH_DisableHook(MH_ALL_HOOKS);
}

// DllMain
BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    switch (fdwReason) {
        case DLL_PROCESS_ATTACH:
            installHooks();
            break;

        case DLL_THREAD_ATTACH:
            break;

        case DLL_THREAD_DETACH:
            break;

        case DLL_PROCESS_DETACH:
            if (lpvReserved != NULL) {
                break;
            }

            break;
    }
    return TRUE; // Successful DLL_PROCESS_ATTACH.
}