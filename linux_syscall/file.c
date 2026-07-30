#include "linux_syscall.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>
#include <aclapi.h>
#include "../utils/win32.h"
#include "../utils/error.h"

#pragma comment(lib, "advapi32.lib")

#define _TRANSERR(Err) RtlWin32ErrorToPosix(Err)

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

    if (fd == 0 || fd == 1 || fd == 2) {
        // Special handling stdin/out/err
        FdTable.Table[fd].Handle = handle;
        LeaveCriticalSection(&FdCs);
        return 0;
    }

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

ssize_t sys_read(int fd, char* buf, size_t count) {
    HANDLE hFile = RtlPosixFdToHandle(fd);

    DWORD bytesRead = 0;
    DWORD bytesToRead = count > MAXDWORD ? MAXDWORD : (DWORD)count;
    BOOL ret = ReadFile(
        hFile,
        buf,
        bytesToRead,
        &bytesRead,
        NULL
    );
    
    if (ret) {
        return (ssize_t)bytesRead;
    }
    
    return -_TRANSERR(GetLastError());
}

ssize_t sys_readv(int fd, const struct iovec* iov, int iovcnt) {
    ssize_t total = 0;

    if (!iov || iovcnt < 0 || iovcnt > 1024) {
        return -EINVAL;
    }

    for (int i = 0; i < iovcnt; ++i) {
        char* p = (char*)iov[i].iov_base;
        size_t left = iov[i].iov_len;

        while (left) {
            ssize_t n = sys_read(fd, p, left);

            if (n < 0) {
                return total ? total : n;
            }

            if (n == 0) {
                return total;
            }

            total += n;
            p += n;
            left -= (size_t)n;
        }
    }

    return total;
}

ssize_t sys_write(int fd, const char* buf, size_t count) {
    HANDLE hFile = RtlPosixFdToHandle(fd);

    DWORD bytesWritten = 0;
    DWORD bytesToWrite = count > MAXDWORD ? MAXDWORD : (DWORD)count;
    BOOL ret = WriteFile(
        hFile,
        buf,
        bytesToWrite,
        &bytesWritten,
        NULL
    );

    if (ret) {
        return (ssize_t)bytesWritten;
    }
    
    return -_TRANSERR(GetLastError());
}

ssize_t sys_writev(int fd, const struct iovec* iov, int iovcnt) {
    ssize_t total = 0;

    if (!iov || iovcnt < 0 || iovcnt > 1024) {
        return -EINVAL;
    }

    for (int i = 0; i < iovcnt; ++i) {
        const char* p = (const char*)iov[i].iov_base;
        size_t left = iov[i].iov_len;

        while (left) {
            ssize_t n = sys_write(fd, p, left);
            if (n < 0) {
                return total ? total : n;
            }
            if (n == 0) {
                return total;
            }
            total += n;
            p += n;
            left -= (size_t)n;
        }
    }

    return total;
}

#define LINUX_TIOCGWINSZ 0x5413
#define LINUX_TCGETS     0x5401

typedef struct _LINUX_WINSIZE {
    unsigned short ws_row;
    unsigned short ws_col;
    unsigned short ws_xpixel;
    unsigned short ws_ypixel;
} LINUX_WINSIZE;

int sys_ioctl(int fd, unsigned long request, void* argp) {
    HANDLE hFile = RtlPosixFdToHandle(fd);
    DWORD mode = 0;

    switch (request) {
    case LINUX_TIOCGWINSZ: {
        LINUX_WINSIZE* ws = (LINUX_WINSIZE*)argp;
        CONSOLE_SCREEN_BUFFER_INFO csbi;

        if (!ws) {
            return -EINVAL;
        }

        // Special handling not console
        if (!GetConsoleMode(hFile, &mode)) {
            return -ENOTTY;
        }

        ws->ws_row = 25;
        ws->ws_col = 80;
        ws->ws_xpixel = 0;
        ws->ws_ypixel = 0;

        if (hFile && hFile != INVALID_HANDLE_VALUE &&
            GetConsoleScreenBufferInfo(hFile, &csbi)) {
            ws->ws_col = (unsigned short)(csbi.srWindow.Right - csbi.srWindow.Left + 1);
            ws->ws_row = (unsigned short)(csbi.srWindow.Bottom - csbi.srWindow.Top + 1);
        }
        return 0;
    }

    case LINUX_TCGETS:
        return -ENOTTY;

    default:
        break;
    }

    return -ENOTTY;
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
    DWORD ret = 0;

    if (!buf) {
        result = _TRANSERR(ERROR_INVALID_PARAMETER);
        goto End;
    }
    
    bufW = (LPWSTR)_myalloc((size + 10) * sizeof(WCHAR));
    ret = GetCurrentDirectoryW(size + 10, bufW);
    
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

static DWORD ModeBitsToFileRights(unsigned bits)
{
    DWORD r = 0;

    if (bits & 4)
        r |= FILE_GENERIC_READ;

    if (bits & 2)
        r |= FILE_GENERIC_WRITE;

    if (bits & 1)
        r |= FILE_GENERIC_EXECUTE;

    return r;
}

static void AddAccessEntry(
    EXPLICIT_ACCESSW *ea,
    ULONG *count,
    PSID sid,
    DWORD rights
) {
    if (!sid || rights == 0)
        return;

    ZeroMemory(&ea[*count], sizeof(EXPLICIT_ACCESSW));

    ea[*count].grfAccessPermissions = rights;
    ea[*count].grfAccessMode = SET_ACCESS;
    ea[*count].grfInheritance = NO_INHERITANCE;

    ea[*count].Trustee.TrusteeForm = TRUSTEE_IS_SID;
    ea[*count].Trustee.TrusteeType = TRUSTEE_IS_UNKNOWN;
    ea[*count].Trustee.ptstrName = (LPWSTR)sid;

    (*count)++;
}

static DWORD MakeEmptyAcl(PACL *outAcl)
{
    PACL acl = (PACL)LocalAlloc(LPTR, sizeof(ACL));
    if (!acl)
        return ERROR_NOT_ENOUGH_MEMORY;

    if (!InitializeAcl(acl, sizeof(ACL), ACL_REVISION)) {
        DWORD err = GetLastError();
        LocalFree(acl);
        return err;
    }

    *outAcl = acl;
    return ERROR_SUCCESS;
}

int sys_chmod(const char *path, unsigned mode)
{
    DWORD err;
    int result = 0;
    PSECURITY_DESCRIPTOR sd = NULL;
    PSID ownerSid = NULL;
    PSID groupSid = NULL;
    PSID everyoneSid = NULL;
    PACL newDacl = NULL;
    DWORD attr = 0;
    ULONG count = 0;
    EXPLICIT_ACCESSW ea[3];

    SID_IDENTIFIER_AUTHORITY worldAuth = SECURITY_WORLD_SID_AUTHORITY;

    LPWSTR pathW = RtlUtf8ToWide(path);

    err = GetNamedSecurityInfoW(
        (LPWSTR)pathW,
        SE_FILE_OBJECT,
        OWNER_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION,
        &ownerSid,
        &groupSid,
        NULL,
        NULL,
        &sd
    );

    if (err != ERROR_SUCCESS) {
        result = -_TRANSERR(err);
        goto End;
    }

    if (!AllocateAndInitializeSid(
            &worldAuth,
            1,
            SECURITY_WORLD_RID,
            0, 0, 0, 0, 0, 0, 0,
            &everyoneSid)) {
        result = -_TRANSERR(GetLastError());
        goto End;
    }

    AddAccessEntry(&ea[0], &count, ownerSid,    ModeBitsToFileRights((mode >> 6) & 7));
    AddAccessEntry(&ea[0], &count, groupSid,    ModeBitsToFileRights((mode >> 3) & 7));
    AddAccessEntry(&ea[0], &count, everyoneSid, ModeBitsToFileRights((mode >> 0) & 7));

    if (count) {
        err = SetEntriesInAclW(count, ea, NULL, &newDacl);
    } else {
        err = MakeEmptyAcl(&newDacl);
    }

    if (err != ERROR_SUCCESS) {
        result = -_TRANSERR(err);
        goto End;
    }

    err = SetNamedSecurityInfoW(
        (LPWSTR)pathW,
        SE_FILE_OBJECT,
        DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION,
        NULL,
        NULL,
        newDacl,
        NULL
    );

    /*
     * 可选：同步 FILE_ATTRIBUTE_READONLY
     */
    if (err == ERROR_SUCCESS) {
        attr = GetFileAttributesW(pathW);

        if (attr != INVALID_FILE_ATTRIBUTES) {
            if ((mode & 0222) == 0)
                attr |= FILE_ATTRIBUTE_READONLY;
            else
                attr &= ~FILE_ATTRIBUTE_READONLY;

            SetFileAttributesW(pathW, attr);
        }
    }

End:
    if (newDacl)
        LocalFree(newDacl);

    if (everyoneSid)
        FreeSid(everyoneSid);

    if (sd)
        LocalFree(sd);

    _myfree(pathW);

    return result;
}

static int RtlAccessCheckResultToPosix(DWORD e)
{
    switch (e) {
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
        return ENOENT;
    case ERROR_ACCESS_DENIED:
        return EACCES;
    default:
        return EACCES;
    }
}

static DWORD RtlPosixAccessToNt(int mode, DWORD attrs)
{
    DWORD access = 0;
    int is_dir = (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;

    if (mode & R_OK) {
        access |= is_dir ? FILE_LIST_DIRECTORY : FILE_READ_DATA;
    }

    if (mode & W_OK) {
        if (is_dir) {
            access |= FILE_ADD_FILE |
                      FILE_ADD_SUBDIRECTORY |
                      FILE_DELETE_CHILD;
        } else {
            access |= FILE_WRITE_DATA;
        }
    }

    if (mode & X_OK) {
        access |= is_dir ? FILE_TRAVERSE : FILE_EXECUTE;
    }

    return access;
}

int sys_access(const char *path, int mode)
{
    DWORD attrs;
    DWORD desired;
    DWORD err;
    PSECURITY_DESCRIPTOR sd = NULL;
    HANDLE token = NULL;
    HANDLE imp_token = NULL;
    BOOL access_ok = FALSE;
    DWORD granted = 0;
    WINBOOL ret = TRUE;
    int result = 0;

    BYTE priv_buf[1024];
    PPRIVILEGE_SET privs = (PPRIVILEGE_SET)priv_buf;
    DWORD priv_len = sizeof(priv_buf);

    GENERIC_MAPPING mapping = {
        FILE_GENERIC_READ,
        FILE_GENERIC_WRITE,
        FILE_GENERIC_EXECUTE,
        FILE_ALL_ACCESS
    };

    LPWSTR pathW = RtlUtf8ToWide(path);

    if (mode & ~(R_OK | W_OK | X_OK)) {
        result = -EINVAL;
        goto End;
    }

    attrs = GetFileAttributesW(pathW);
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        result = -RtlAccessCheckResultToPosix(GetLastError());
        goto End;
    }

    if (mode == F_OK) {
        result = 0;
        goto End;
    }

    /*
     * Windows readonly 属性不是 DACL。
     * 如果是普通文件并且请求 W_OK，readonly 应视为不可写。
     */
    if ((mode & W_OK) &&
        !(attrs & FILE_ATTRIBUTE_DIRECTORY) &&
        (attrs & FILE_ATTRIBUTE_READONLY)) 
    {
        result = -EACCES;
        goto End;
    }

    desired = RtlPosixAccessToNt(mode, attrs);

    err = GetNamedSecurityInfoW(
        (LPWSTR)pathW,
        SE_FILE_OBJECT,
        OWNER_SECURITY_INFORMATION |
        GROUP_SECURITY_INFORMATION |
        DACL_SECURITY_INFORMATION,
        NULL,
        NULL,
        NULL,
        NULL,
        &sd
    );

    if (err != ERROR_SUCCESS) {
        result = -RtlAccessCheckResultToPosix(err);
        goto End;
    }

    ret = OpenProcessToken(
        GetCurrentProcess(),
        TOKEN_QUERY | TOKEN_DUPLICATE,
        &token
    );

    if (!ret) {
        err = GetLastError();
        result = -RtlAccessCheckResultToPosix(err);
        goto End;
    }

    /*
     * AccessCheck 需要 impersonation token。
     */
    if (!DuplicateToken(token, SecurityImpersonation, &imp_token)) {
        err = GetLastError();
        result = -RtlAccessCheckResultToPosix(err);
        goto End;
    }

    MapGenericMask(&desired, &mapping);

    ret = AccessCheck(
        sd,
        imp_token,
        desired,
        &mapping,
        privs,
        &priv_len,
        &granted,
        &access_ok
    );

    if (!ret) {
        err = GetLastError();
        result = -RtlAccessCheckResultToPosix(err);
        goto End;
    }

    result = access_ok ? 0 : -EACCES;

End:
    CloseHandle(imp_token);
    CloseHandle(token);
    LocalFree(sd);
    _myfree(pathW);

    return result;
}

#endif
