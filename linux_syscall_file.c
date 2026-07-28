#include "linux_syscall.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>
#include "win32.h"

#define _TRANSERR(Err) RtlWin32ErrorToPosix(Err)

typedef struct _FD_ENTRY {
    HANDLE Handle;
} FD_ENTRY, *PFD_ENTRY;

typedef struct _FD_TABLE {
    FD_ENTRY Table[MAXFD];
    DWORD NextHint;
} FD_TABLE, *PFD_TABLE;

FD_TABLE FdTable;
CRITICAL_SECTION FdCs;

static void RtlFdInitIfNeed() {
    static BOOL Inited;
    if (!Inited) {
        InitializeCriticalSection(&FdCs);
        EnterCriticalSection(&FdCs);

        FdTable.NextHint = 3;

        FdTable.Table[0].Handle = GetStdHandle(STD_INPUT_HANDLE);
        FdTable.Table[1].Handle = GetStdHandle(STD_OUTPUT_HANDLE);
        FdTable.Table[2].Handle = GetStdHandle(STD_ERROR_HANDLE);

        Inited = TRUE;
        LeaveCriticalSection(&FdCs);
    }
}

PFD_ENTRY RtlGetFdEntry(int fd) {
    if (fd >= 0 && fd < MAXFD) {
        return &FdTable.Table[fd];
    }
    return NULL;
}

int RtlAllocateFd() {
    RtlFdInitIfNeed();

    EnterCriticalSection(&FdCs);

    for (DWORD i = FdTable.NextHint; i < MAXFD; i++) {
        if (FdTable.Table[i].Handle == NULL) {
            
            FdTable.NextHint += 1;
            while (FdTable.Table[FdTable.NextHint].Handle != NULL &&
                   FdTable.NextHint < MAXFD)
            {
                ++FdTable.NextHint;
            }

            FdTable.Table[i].Handle = INVALID_HANDLE_VALUE;
            LeaveCriticalSection(&FdCs);
            return i;
        }
    }
    
    LeaveCriticalSection(&FdCs);
    return -_TRANSERR(ERROR_ALLOTTED_SPACE_EXCEEDED);
}

int RtlCloseFd(int fd) {
    int result = 0;
    HANDLE h = NULL;
    WINBOOL ret = 0;

    EnterCriticalSection(&FdCs);

    PFD_ENTRY entry = RtlGetFdEntry(fd);
    if (!entry) {
        result = -_TRANSERR(ERROR_INVALID_PARAMETER);
        goto End;
    }
    
    if (entry->Handle == NULL) {
        result = 0;
        goto End;
    }
    
    h = entry->Handle;
    ret = CloseHandle(h);
    if (!ret) {
        result = -_TRANSERR(GetLastError());
        goto End;
    }

    entry->Handle = NULL;
    if (fd < FdTable.NextHint) {
        FdTable.NextHint = fd;
    }

End:
    LeaveCriticalSection(&FdCs);
    return result;
}

int RtlSetFd(int fd, HANDLE handle) {
    int result = 0;

    EnterCriticalSection(&FdCs);

    PFD_ENTRY entry = RtlGetFdEntry(fd);
    if (!entry) {
        result = -_TRANSERR(ERROR_INVALID_PARAMETER);
        goto End;
    }

    if (entry->Handle && entry->Handle != INVALID_HANDLE_VALUE) {
        result = RtlCloseFd(fd);
        if (result != 0) {
            goto End;
        }
    }

    entry->Handle = handle;
    
End:
    LeaveCriticalSection(&FdCs);
    return result;
}

HANDLE RtlPosixFdToHandle(int fd) {
    RtlFdInitIfNeed();
    PFD_ENTRY entry = RtlGetFdEntry(fd);
    if (!entry) {
        return INVALID_HANDLE_VALUE;
    }
    return entry->Handle;
}

size_t sys_read(int fd, char* buf, size_t count) {
    HANDLE hFile = RtlPosixFdToHandle(fd);

    size_t bytesRead = 0;
    BOOL ret = ReadFile(
        hFile,
        buf,
        count,
        (LPDWORD)&bytesRead,
        NULL
    );
    
    if (ret) {
        return bytesRead;
    }
    
    errno = _TRANSERR(GetLastError());
    return (size_t)-1;
}

size_t sys_write(int fd, const char* buf, size_t count) {
    HANDLE hFile = RtlPosixFdToHandle(fd);

    size_t bytesWritten = 0;
    BOOL ret = WriteFile(
        hFile,
        buf,
        count,
        (LPDWORD)&bytesWritten,
        NULL
    );

    if (ret) {
        return bytesWritten;
    }
    
    errno = _TRANSERR(GetLastError());
    return (size_t)-1;
}

typedef struct _CreateFileInfo {
    DWORD dwDesiredAccess;
    DWORD dwShareMode;
    DWORD dwCreationDisposition;
    DWORD dwFlagsAndAttributes;
} CreateFileInfo;

static CreateFileInfo RtlPosixOpenToCreateFile(int flags) {
    CreateFileInfo info = {0};
    info.dwDesiredAccess = 0;
    info.dwShareMode  = FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;
    info.dwCreationDisposition   = OPEN_EXISTING;
    info.dwFlagsAndAttributes  = FILE_ATTRIBUTE_NORMAL;

    /* access */
    switch (flags & O_ACCMODE) {
    case O_RDONLY:
        info.dwDesiredAccess = GENERIC_READ;
        break;
    case O_WRONLY:
        info.dwDesiredAccess = GENERIC_WRITE;
        break;
    case O_RDWR:
        info.dwDesiredAccess = GENERIC_READ | GENERIC_WRITE;
        break;
    }

    /* append */
    if (flags & O_APPEND) {
        info.dwDesiredAccess &= ~GENERIC_WRITE;
        info.dwDesiredAccess |= FILE_APPEND_DATA;
    }

    /* creation disposition */
    if (flags & O_CREAT) {
        if (flags & O_EXCL)
            info.dwCreationDisposition = CREATE_NEW;
        else if (flags & O_TRUNC)
            info.dwCreationDisposition = CREATE_ALWAYS;
        else
            info.dwCreationDisposition = OPEN_ALWAYS;
    } else {
        if (flags & O_TRUNC)
            info.dwCreationDisposition = TRUNCATE_EXISTING;
        else
            info.dwCreationDisposition = OPEN_EXISTING;
    }

    /* special flags */
    if (flags & O_SYNC)
        info.dwFlagsAndAttributes |= FILE_FLAG_WRITE_THROUGH;

    if (flags & O_DIRECT)
        info.dwFlagsAndAttributes |= FILE_FLAG_NO_BUFFERING;

    if (flags & O_DIRECTORY)
        info.dwFlagsAndAttributes |= FILE_FLAG_BACKUP_SEMANTICS;

    if (flags & O_NOFOLLOW)
        info.dwFlagsAndAttributes |= FILE_FLAG_OPEN_REPARSE_POINT;

    return info;
}

static inline void* _myalloc(size_t length) {
    return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, length);
}

static inline void _myfree(void* memory) {
    HeapFree(GetProcessHeap(), 0, memory);
}

static wchar_t* RtlMultiByteToWide(const char* str, UINT codepage) {
    int len = MultiByteToWideChar(codepage, 0, str, -1, NULL, 0);
    wchar_t* widestr = (wchar_t*)_myalloc((len + 10) * sizeof(wchar_t));
    MultiByteToWideChar(codepage, 0, str, -1, widestr, len + 10);
    return widestr;
}

static wchar_t* RtlAnsiToWide(const char* ansistr) {
    return RtlMultiByteToWide(ansistr, CP_ACP);
}

static wchar_t* RtlUtf8ToWide(const char* utf8str) {
    return RtlMultiByteToWide(utf8str, CP_UTF8);
}

int sys_open(const char* filename, int flags, int mode) {
    int fd = RtlAllocateFd();
    if (fd < 0) {
        return fd;
    }

    CreateFileInfo info = RtlPosixOpenToCreateFile(flags);
    
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    sa.lpSecurityDescriptor = NULL;    
    
    LPWSTR filenameW = RtlUtf8ToWide(filename);
    LPWSTR fullFilenameW = (LPWSTR)_myalloc(65536 * sizeof(WCHAR));
    GetFullPathNameW(filenameW, 65536, fullFilenameW, NULL);
    HANDLE hFile = CreateFileW(
        fullFilenameW,
        info.dwDesiredAccess,
        info.dwShareMode,
        &sa,
        info.dwCreationDisposition,
        info.dwFlagsAndAttributes,
        NULL
    );
    DWORD lastError = GetLastError();
    _myfree(filenameW);
    _myfree(fullFilenameW);

    if (hFile == INVALID_HANDLE_VALUE) {
        return -_TRANSERR(lastError);
    }
    
    RtlSetFd(fd, hFile);
    return fd;
}

int sys_close(int fd) {
    return RtlCloseFd(fd);
}

static inline DWORD RtlPosixWhenceToNt(int whence) {
    switch (whence) {
    case SEEK_SET:  return FILE_BEGIN;
    case SEEK_CUR:  return FILE_CURRENT;
    case SEEK_END:  return FILE_END;
    default:        break;
    }
    return -1;
}

off_t sys_lseek(int fd, off_t offset, int whence) {
    HANDLE hFile = RtlPosixFdToHandle(fd);
    DWORD ret = SetFilePointer(hFile, offset, NULL, RtlPosixWhenceToNt(whence));
    if (ret == INVALID_SET_FILE_POINTER) {
        return (off_t)_TRANSERR(GetLastError());
    }
    return (off_t)ret;
}

int sys_dup(int oldfd) {
    int fd = RtlAllocateFd();
    int result = 0;
    if (fd < 0) {
        return fd;
    }
    
    HANDLE hFile = RtlPosixFdToHandle(oldfd);
    HANDLE hNew = NULL;
    WINBOOL ret = DuplicateHandle(
        GetCurrentProcess(),
        hFile,
        GetCurrentProcess(),
        &hNew,
        0,
        TRUE,
        DUPLICATE_SAME_ACCESS
    );

    if (!ret) {
        return -_TRANSERR(GetLastError());
    }
    
    result = RtlSetFd(fd, hNew);
    if (result < 0) {
        CloseHandle(hNew);
        return result;
    }
    
    return fd;
}

int sys_dup2(int oldfd, int newfd) {
    int result = 0;
    
    HANDLE hFile = RtlPosixFdToHandle(oldfd);
    HANDLE hNew = NULL;
    WINBOOL ret = DuplicateHandle(
        GetCurrentProcess(),
        hFile,
        GetCurrentProcess(),
        &hNew,
        0,
        TRUE,
        DUPLICATE_SAME_ACCESS
    );

    if (!ret) {
        return -_TRANSERR(GetLastError());
    }

    result = RtlSetFd(newfd, hNew);
    if (result < 0) {
        CloseHandle(hNew);
        return result;
    }
    
    return newfd;
}

int sys_chdir(const char *path) {
    LPWSTR pathW = RtlUtf8ToWide(path);
    WINBOOL ret = SetCurrentDirectoryW(pathW);
    DWORD lastError = GetLastError();
    _myfree(pathW);

    if (!ret) {
        return -_TRANSERR(lastError);
    }
    return 0;
}

static inline char* RtlWideToMultiByte(const wchar_t* wstr, UINT codepage) {
    int len = WideCharToMultiByte(codepage, 0, wstr, -1, NULL, 0, NULL, NULL);
    char* str = (char*)_myalloc(len + 10);
    WideCharToMultiByte(codepage, 0, wstr, -1, str, len + 10, NULL, NULL);
    return str;
}

static inline char* RtlWideToUtf8(const wchar_t* wstr) {
    return RtlWideToMultiByte(wstr, CP_UTF8);
}

int sys_getcwd(char *buf, unsigned long size) {
    int result = 0;
    LPWSTR bufW = NULL;
    char* utf8buf = NULL;

    if (!buf) {
        result = _TRANSERR(ERROR_INVALID_PARAMETER);
        goto End;
    }
    
    bufW = (LPWSTR)_myalloc((size + 10) * sizeof(WCHAR));
    DWORD ret = GetCurrentDirectoryW(size + 10, bufW);
    
    if (!ret) {
        result = _TRANSERR(GetLastError());
        goto End;
    }

    utf8buf = RtlWideToUtf8(bufW);
    lstrcpynA(buf, utf8buf, size);
    
End:
    _myfree(bufW);
    _myfree(utf8buf);
    return result;
}

int sys_rename(const char *oldpath, const char *newpath) {
    if (!oldpath || !newpath) {
        return 0;
    }
    
    LPWSTR oldpathW = RtlUtf8ToWide(oldpath);
    LPWSTR newpathW = RtlUtf8ToWide(newpath);

    WINBOOL ret = MoveFileW(oldpathW, newpathW);
    DWORD lastError = GetLastError();

    _myfree(oldpathW);
    _myfree(newpathW);

    if (!ret) {
        return -_TRANSERR(lastError);
    }
    
    return 0;
}

int sys_unlink(const char *path) {
    LPWSTR pathW = RtlUtf8ToWide(path);
    WINBOOL ret = DeleteFileW(pathW);
    DWORD lastError = GetLastError();
    _myfree(pathW);

    if (!ret) {
        return -_TRANSERR(lastError);
    }
    
    return 0;
}

#endif