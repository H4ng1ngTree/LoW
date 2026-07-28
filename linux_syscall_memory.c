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

#include "win32.h"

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
    int ret = RtlMmapToVirtualAlloc(addr, length, prot, flags, &params);
    if (ret != MMAP_TO_VA_OK) {
        errno = _TRANSERR(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    
    if (params.need_file_mapping) {
        HANDLE hFile = RtlPosixFdToHandle(fd);
        HANDLE hMap = CreateFileMappingW(
            hFile,
            NULL,
            params.flProtect,
            0, 0,
            NULL
        );
        if (hMap == NULL) {
            errno = _TRANSERR(GetLastError());
            return NULL;
        }
        
        LPVOID p = MapViewOfFile(hMap, RtlMmapProtToMapAccess(prot), 0, offset, params.dwSize);
        CloseHandle(hMap);
        if (p == NULL) {
            errno = _TRANSERR(GetLastError());
            return NULL;
        }
        return p;
    } else {
        LPVOID p = VirtualAlloc(
            params.lpAddress,
            params.dwSize,
            params.flAllocationType,
            params.flProtect
        );
        if (!p) {
            errno = _TRANSERR(GetLastError());
            return NULL;
        }
        return p;
    }
    
    return NULL;
}

int sys_mprotect(void* addr, size_t size, int prot) {
    DWORD protect = RtlMmapProtToPageProtect(prot);
    if (protect == -1) {
        errno = _TRANSERR(ERROR_INVALID_PARAMETER);
        return -1;
    }
    
    DWORD oldProtect = 0;
    WINBOOL ret = VirtualProtect(addr, size, protect, &oldProtect);
    if (!ret) {
        errno = _TRANSERR(GetLastError());
        return -1;
    }
    return 0;
}

int sys_munmap(void* addr, size_t length) {
    MEMORY_BASIC_INFORMATION info;
    if (!VirtualQuery(addr, &info, sizeof(info))) {
        errno = _TRANSERR(GetLastError());
        return -1;
    }

    if (info.Type & MEM_MAPPED) {
        // Mapping from file
        WINBOOL ret = UnmapViewOfFile(addr);
        if (!ret) {
            errno = _TRANSERR(GetLastError());
            return -1;
        }
        return 0;
    } else {
        // Normal
        WINBOOL ret = VirtualFree(addr, 0, MEM_RELEASE);
        if (!ret) {
            errno = _TRANSERR(GetLastError());
            return -1;
        }
        return 0;
    }
    return -1;
}

#endif