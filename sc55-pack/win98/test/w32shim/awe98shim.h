/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU-AWE */
/* awe98shim.h - extra Win32 for the native helper/awe.cpp test (awehand.cpp); force-included (-include) */
#pragma once
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#ifdef __cplusplus
typedef pthread_mutex_t CRITICAL_SECTION;
static inline void InitializeCriticalSection(CRITICAL_SECTION* c) { pthread_mutexattr_t a; pthread_mutexattr_init(&a); pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE); pthread_mutex_init(c, &a); }
static inline void EnterCriticalSection(CRITICAL_SECTION* c) { pthread_mutex_lock(c); }
static inline void LeaveCriticalSection(CRITICAL_SECTION* c) { pthread_mutex_unlock(c); }
static inline void DeleteCriticalSection(CRITICAL_SECTION*) {}
#define MEM_COMMIT 0x1000
#define MEM_RESERVE 0x2000
#define MEM_RELEASE 0x8000
#define PAGE_READWRITE 4
static inline void* VirtualAlloc(void*, size_t n, DWORD, DWORD) { return calloc(1, n); }
static inline BOOL VirtualFree(void* p, size_t, DWORD) { free(p); return 1; }
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFFu
#define FILE_ATTRIBUTE_DIRECTORY 0x10
static inline DWORD GetFileAttributesA(const char*) { return INVALID_FILE_ATTRIBUTES; }
static inline DWORD GetPrivateProfileStringA(const char*, const char*, const char* d, char* b, DWORD n, const char*) { strncpy(b, d ? d : "", n); b[n - 1] = 0; return (DWORD)strlen(b); }
static inline UINT GetPrivateProfileIntA(const char*, const char*, int d, const char*) { return (UINT)d; }
static inline BOOL WritePrivateProfileStringA(const char*, const char*, const char*, const char*) { return 1; }
typedef struct { DWORD dwFileAttributes; DWORD a[6]; DWORD nFileSizeHigh, nFileSizeLow; } WIN32_FILE_ATTRIBUTE_DATA;
enum { GetFileExInfoStandard };
static inline BOOL GetFileAttributesExA(const char*, int, void*) { return 0; }
static inline HANDLE GetCurrentThread(void) { return 0; }
#define lstrcmpiA strcasecmp
#define _strnicmp strncasecmp
static inline DWORD GetPrivateProfileSectionA(const char*, char* b, DWORD, const char*) { b[0] = b[1] = 0; return 0; }
static inline BOOL DeleteFileA(const char*) { return 0; }
static inline BOOL MoveFileA(const char*, const char*) { return 0; }
static inline BOOL CreateDirectoryA(const char*, void*) { return 0; }
static inline BOOL CopyFileA(const char*, const char*, BOOL) { return 0; }
#define nFileSizeHigh nFileSizeLow   /* the shim's find data has only the low size (test files are small) */
#ifndef MemoryBarrier
#define MemoryBarrier() __sync_synchronize()
#endif
#ifndef THREAD_PRIORITY_ABOVE_NORMAL
#define THREAD_PRIORITY_ABOVE_NORMAL 1
#endif
extern DWORD g_test_tick;                       // the test's clock (ms), so "10 s idle" takes no 10 s
#define GetTickCount() (g_test_tick)
#endif
