#ifndef LINUX_SYSCALL_H
#define LINUX_SYSCALL_H

#include "linux_defs.h"
#include <stdint.h>

#ifdef __cplusplus
#ifndef restrict
#define restrict
#endif
extern "C" {
#endif

typedef void* HANDLE;

typedef struct _FD_ENTRY {
    HANDLE Handle;
} FD_ENTRY, *PFD_ENTRY;

struct iovec {
    void*  iov_base;
    size_t iov_len;
};

int RtlAllocateFd();
int RtlCloseFd(int fd);
HANDLE RtlPosixFdToHandle(int fd);
PFD_ENTRY RtlGetFdEntry(int fd);

/* file */
ssize_t sys_read(int fd, char* buf, size_t count);
ssize_t sys_readv(int fd, const struct iovec* iov, int iovcnt);
ssize_t sys_write(int fd, const char* buf, size_t count);
ssize_t sys_writev(int fd, const struct iovec* iov, int iovcnt);
int sys_open(const char* filename, int flags, int mode);
int sys_ioctl(int fd, unsigned long request, void* argp);
int sys_close(int fd);
off_t sys_lseek(int fd, off_t offset, int whence);
int sys_dup(int oldfd);
int sys_dup2(int oldfd, int newfd);
int sys_chdir(const char *path);
int sys_getcwd(char *buf, unsigned long size);
int sys_rename(const char *oldpath, const char *newpath);
int sys_unlink(const char *path);
int sys_chmod(const char *path, unsigned mode);
int sys_access(const char *path, int mode);

/* process */
pid_t sys_getpid(void);
pid_t sys_getppid(void);
int sys_exit(int status);
int sys_kill(pid_t pid, int sig);
pid_t sys_fork(void);
pid_t sys_waitpid(pid_t pid, int *wstatus, int options);
int sys_execve(const char *path, char *const argv[], char *const envp[]);
int sys_exit_group(int status);

/* memory */
void* sys_mmap(void* addr, size_t length, int prot, int flags, int fd, off_t offset);
int sys_mprotect(void* addr, size_t size, int prot);
int sys_munmap(void* addr, size_t length);
void* sys_brk(void* brk);

/* timer */
typedef struct linux_timespec {
    int64_t tv_sec;
    int64_t tv_nsec;
} linux_timespec;
time_t sys_time(time_t* tloc);
int sys_clock_gettime(int clockid, linux_timespec* tp);

/* sys control */
uint64_t LoWReadFsBase(void);
void LoWWriteFsBase(uint64_t value);
void LoWSetLinuxFsBase(uint64_t value);
uint64_t LoWGetLinuxFsBase(void);
int sys_arch_prctl(int op, void* addr);
int sys_set_tid_address(int *tidptr);

/* network */
struct sockaddr;
struct msghdr;
int sys_socket(int domain, int type, int protocol);
int sys_accept(int sockfd, struct sockaddr* addr, socklen_t* addrlen);
int sys_bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
int sys_connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
int sys_getpeername(int sockfd, struct sockaddr* addr, socklen_t* addrlen);
int sys_getsockname(int sockfd, struct sockaddr* address, socklen_t * addrlen);
int sys_getsockopt(int sockfd, int level, int optname, void* optval, socklen_t* optionlen);
int sys_setsockopt(int sockfd, int level, int optname, const void* optval, socklen_t optlen);
int sys_listen(int sockfd, int backlog);
size_t sys_recv(int sockfd, void* buf, size_t size, int flags);
size_t sys_recvfrom(int sockfd, void* buf, size_t size, int flags, struct sockaddr* src_addr, socklen_t * addrlen);
size_t sys_recvmsg(int sockfd, struct msghdr *msg, int flags);
size_t sys_send(int sockfd, const void* buf, size_t size, int flags);
size_t sys_sendto(int sockfd, const void* buf, size_t size, int flags, const struct sockaddr *dest_addr, socklen_t addrlen);
size_t sys_sendmsg(int sockfd, const struct msghdr *msg, int flags);

#ifdef __cplusplus
}
#endif

#endif
