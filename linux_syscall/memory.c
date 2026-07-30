#include "linux_syscall.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>
#include <winternl.h>

#include "../utils/win32.h"
#include "../utils/error.h"
#include "../utils/debug.h"

#define _TRANSERR(Err) RtlWin32ErrorToPosix(Err)

typedef struct _VIRTUALALLOC_PARAMS {
    LPVOID lpAddress;
    SIZE_T dwSize;
    DWORD  flAllocationType;
    DWORD  flProtect;

    int exact_address;          /* MAP_FIXED / MAP_FIXED_NOREPLACE */
    int need_file_mapping;      /* 走 CreateFileMapping + MapViewOfFile */
    int after_VirtualLock;      /* MAP_LOCKED 后处理 */
    int after_touch_pages;      /* MAP_POPULATE 后处理 */
    int want_low_2gb;           /* MAP_32BIT */
    int linux_noreserve;        /* MAP_NORESERVE */
} VIRTUALALLOC_PARAMS;

enum {
    MMAP_TO_VA_OK       = 0,
    MMAP_TO_VA_EINVAL   = -1,
    MMAP_TO_VA_BAD_PROT = -2
};

static DWORD RtlMmapProtToPageProtect(int prot)
{
    int p = prot & (PROT_READ | PROT_WRITE | PROT_EXEC);

    switch (p) {
    case PROT_NONE:                             return PAGE_NOACCESS;
    case PROT_READ:                             return PAGE_READONLY;
    case PROT_WRITE:
    case PROT_READ | PROT_WRITE:                return PAGE_READWRITE;
    case PROT_EXEC:                             return PAGE_EXECUTE;
    case PROT_READ | PROT_EXEC:                 return PAGE_EXECUTE_READ;
    case PROT_WRITE | PROT_EXEC:
    case PROT_READ | PROT_WRITE | PROT_EXEC:    return PAGE_EXECUTE_READWRITE;
    default:                                    break;
    }
    return -1;
}

static int RtlMmapToVirtualAlloc(void *addr, size_t length, int prot, int flags, VIRTUALALLOC_PARAMS *out) {
    DWORD protect;
    int map_type;

    if (!out || length == 0)
        return MMAP_TO_VA_EINVAL;

    memset(out, 0, sizeof(*out));

    if ((protect = RtlMmapProtToPageProtect(prot)) == -1)
        return MMAP_TO_VA_BAD_PROT;

    map_type = flags & MAP_TYPE;

    out->lpAddress = NULL;
    out->dwSize = length;
    out->flAllocationType = MEM_RESERVE | MEM_COMMIT;
    out->flProtect = protect;

    if (flags & (MAP_FIXED | MAP_FIXED_NOREPLACE)) {
        out->lpAddress = (LPVOID)addr;
        out->exact_address = 1;
    }

    if (flags & MAP_HUGETLB) {
        out->flAllocationType |= MEM_LARGE_PAGES;
    }

    if (flags & MAP_LOCKED) {
        out->after_VirtualLock = 1;
    }

    if (flags & MAP_POPULATE) {
        out->after_touch_pages = 1;
    }

    if (flags & MAP_32BIT) {
        out->want_low_2gb = 1;
    }

    if (flags & MAP_NORESERVE) {
        out->linux_noreserve = 1;
    }

    if (!(flags & MAP_ANONYMOUS)) {
        out->need_file_mapping = 1;
    }

    if (map_type == MAP_SHARED || map_type == MAP_SHARED_VALIDATE) {
        out->need_file_mapping = 1;
    }

    return MMAP_TO_VA_OK;
}

static DWORD RtlMmapProtToMapAccess(int prot) {
    DWORD access = 0;
    if (prot & PROT_READ) {
        access |= FILE_MAP_READ;
    }
    if (prot & PROT_WRITE) {
        access |= FILE_MAP_WRITE;
    }
    if (prot & PROT_EXEC) {
        access |= FILE_MAP_EXECUTE;
    }
    return access;
}

void* sys_mmap(void* addr, size_t length, int prot, int flags, int fd, off_t offset) {
    VIRTUALALLOC_PARAMS params;
    MEMORY_BASIC_INFORMATION mbi;
    int result = 0;
    LPVOID p = NULL;
    HANDLE hFile = NULL, hMap = NULL;
    int ret = RtlMmapToVirtualAlloc(addr, length, prot, flags, &params);

    if (ret != MMAP_TO_VA_OK) {
        result = ERROR_INVALID_PARAMETER;
        goto End;
    }
    
    if (params.need_file_mapping) {
        hFile = RtlPosixFdToHandle(fd);
        hMap = CreateFileMappingW(
            hFile,
            NULL,
            params.flProtect,
            0, 0,
            NULL
        );
        if (hMap == NULL) {
            result = GetLastError();
            goto End;
        }
        
        p = MapViewOfFile(hMap, RtlMmapProtToMapAccess(prot), 0, offset, params.dwSize);
        CloseHandle(hMap);
        if (p == NULL) {
            result = GetLastError();
            goto End;
        }
        return p;
    } else {
        if (flags & MAP_FIXED) {
            // Special Handling fixed map
            DbgLog("Handling Fixed mmap: %p\n", params.lpAddress);

            if (VirtualQuery(params.lpAddress, &mbi, sizeof(mbi))) {
                if (mbi.Type == MEM_PRIVATE) {
                    // Unmap it
                    ret = VirtualFree(params.lpAddress, params.dwSize, MEM_DECOMMIT);
                    if (!ret) {
                        DbgLog("VirtualFree fail, LastError = %lu\n", GetLastError());
                    }

                    params.flAllocationType &= ~MEM_RESERVE;
                }
            }
        }

        p = VirtualAlloc(
            params.lpAddress,
            params.dwSize,
            params.flAllocationType,
            params.flProtect
        );
        if (!p) {
            result = GetLastError();
            goto End;
        }
        return p;
    }
    
End:
    return (void*)(unsigned long long)(-RtlWin32ErrorToPosix(result));
}

int sys_mprotect(void* addr, size_t size, int prot) {
    int result = 0;
    DWORD oldProtect = 0;
    WINBOOL ret = 0;
    DWORD protect = RtlMmapProtToPageProtect(prot);
    if (protect == -1) {
        result = ERROR_INVALID_PARAMETER;
        goto End;
    }
    
    ret = VirtualProtect(addr, size, protect, &oldProtect);
    if (!ret) {
        result = GetLastError();
        goto End;
    }

End:
    return -RtlWin32ErrorToPosix(result);
}

int sys_munmap(void* addr, size_t length) {
    int result = 0;
    WINBOOL ret = 0;
    MEMORY_BASIC_INFORMATION info;
    if (!VirtualQuery(addr, &info, sizeof(info))) {
        result = GetLastError();
        goto End;
    }

    if (info.Type & MEM_MAPPED) {
        // Mapping from file
        ret = UnmapViewOfFile(addr);
        if (!ret) {
            result = GetLastError();
            goto End;
        }
        return 0;
    } else {
        // Normal
        ret = VirtualFree(addr, 0, MEM_RELEASE);
        if (!ret) {
            result = GetLastError();
            goto End;
        }
        return 0;
    }

End:
    return -RtlWin32ErrorToPosix(result);
}

struct {
    CRITICAL_SECTION Cs;
    PVOID Base;
    PVOID Top;
    SIZE_T ReservedSize;
} HeapArena;

static void InitHeapRequired() {
    static BOOL Inited;
    if (!Inited) {
        InitializeCriticalSection(&HeapArena.Cs);
        EnterCriticalSection(&HeapArena.Cs);

        HeapArena.ReservedSize = 4 * 1024 * 1024 * (SIZE_T)1024;
        HeapArena.Base = VirtualAlloc(
            NULL,
            HeapArena.ReservedSize,
            MEM_RESERVE,
            PAGE_READWRITE
        );

        HeapArena.Top = HeapArena.Base;

        Inited = TRUE;
        LeaveCriticalSection(&HeapArena.Cs);
    }
    
}

void* sys_brk(void* brk) {
    InitHeapRequired();
    PVOID p = NULL;
    WINBOOL ret = 0;
    PVOID OldTop = HeapArena.Top;
    SIZE_T Size = 0;

    EnterCriticalSection(&HeapArena.Cs);

    if (!brk) {
        goto End;
    }
    
    if ((uint64_t)brk > (uint64_t)OldTop) {
        Size = (PBYTE)brk - (PBYTE)OldTop;

        p = VirtualAlloc(
            OldTop,
            Size,
            MEM_COMMIT,
            PAGE_READWRITE
        );

        if (!p) {
            goto End;
        }
        
        HeapArena.Top = brk;
    } else if ((uint64_t)brk < (uint64_t)OldTop) {
        Size = (PBYTE)OldTop - (PBYTE)brk;
        ret = VirtualFree(
            brk,
            Size,
            MEM_DECOMMIT
        );

        if (!ret) {
            goto End;
        }
        
        HeapArena.Top = brk;
    }
    
End:
    LeaveCriticalSection(&HeapArena.Cs);
    return HeapArena.Top;
}

#endif