#include "crt_syscall.h"
#include "linux_syscall.h"

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define SYSCALL_FORWARD(Name, ...) \
    long long r = (long long)sys_##Name(__VA_ARGS__); \
    if (r < 0 && r > -MAX_ERRNO) { \
        errno = (int)-r; \
        return -1;\
    } \
    return r;
    
#define SOCKET_FORWARD(Expr) return sys_##Expr;

/* file */
ssize_t read(int fd, char* buf, size_t count) {
    SYSCALL_FORWARD(read, fd, buf, count);
}

ssize_t write(int fd, const char* buf, size_t count) {
    SYSCALL_FORWARD(write, fd, buf, count);
}

int open(const char* filename, int flags, int mode) {
    SYSCALL_FORWARD(open, filename, flags, mode);
}

int close(int fd) {
    SYSCALL_FORWARD(close, fd);
}

off_t lseek(int fd, off_t offset, int whence) {
    SYSCALL_FORWARD(lseek, fd, offset, whence);
}

int dup(int oldfd) {
    SYSCALL_FORWARD(dup, oldfd);
}

int chdir(const char *path) {
    SYSCALL_FORWARD(chdir, path);
}

char* getcwd(char *buf, unsigned long size) {
    if (!buf) {
        buf = (char*)calloc(65536, sizeof(char));
        size = 65536;
    }

    int r = sys_getcwd(buf, size);
    if (r < 0) {
        errno = -r;
        return NULL;
    }
    return buf;
}

int rename(const char *oldpath, const char *newpath) {
    SYSCALL_FORWARD(rename, oldpath, newpath);
}

int unlink(const char *path) {
    SYSCALL_FORWARD(unlink, path);
}

int chmod(const char *path, unsigned mode) {
    SYSCALL_FORWARD(chmod, path, mode);
}

int access(const char *path, int mode) {
    SYSCALL_FORWARD(access, path, mode);
}

/* process */
pid_t getpid(void) {
    SYSCALL_FORWARD(getpid);
}

pid_t getppid(void) {
    SYSCALL_FORWARD(getppid);
}

void exit(int status) {
    sys_exit(status);
    for (;;) {}
}

int kill(pid_t pid, int sig) {
    SYSCALL_FORWARD(kill, pid, sig);
}

#ifdef _WIN32

// Cover CRT IO Functions
static int crt_vdprintf(int fd, const char *fmt, va_list ap) {
    va_list ap1, ap2;
    va_copy(ap1, ap);
    va_copy(ap2, ap);
    int n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap1);

    if (n <= 0) {
        return n;
    }

    char* buf = (char*)calloc(n + 10, sizeof(char));
    vsnprintf(buf, n + 10, fmt, ap2);
    va_end(ap2);
    
    write(fd, buf, n);
    free(buf);
    return n;
}

static int crt_vdscanf(int fd, const char* fmt, va_list ap) {
    const size_t bufsiz = BUFSIZ;
    const size_t readsiz = bufsiz - 1;
    size_t pos = 0;
    size_t size = 512;
    char* total = (char*)calloc(size, 1);
    char* buf = (char*)calloc(bufsiz, 1);

    while (1) {
        ssize_t rr = read(fd, buf, readsiz);
        if (rr < 0) {
            free(total);
            free(buf);
            return EOF;
        }

        size_t r = (size_t)rr;
        buf[r] = 0;
        
        if (pos + r >= size) {
            size *= 2;
            total = (char*)realloc(total, size);
        }
        
        memcpy(&total[pos], buf, r + 1);
        pos += r;

        if (r < readsiz) {
            break;
        }
    }
    
    int ret = vsscanf(total, fmt, ap);
    free(total);
    free(buf);
    return ret;
}

int scanf(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = crt_vdscanf(0, fmt, ap);
    va_end(ap);
    return n;
}

int printf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = crt_vdprintf(1, fmt, ap);
    va_end(ap);
    return n;
}

int putchar(int ch) {
    unsigned char c = (unsigned char)ch;
    return write(1, (const char *)&c, 1) == 1 ? ch : EOF;
}

int puts(const char *s) {
    size_t n = strlen(s);
    write(1, s, n);
    write(1, "\n", 1);
    return (int)n + 1;
}

int getchar(void) {
    unsigned char c = 0;
    return read(0, (char*)&c, 1) == 1 ? (int)c : EOF;
}

pid_t fork(void) {
    fflush(NULL);
    SYSCALL_FORWARD(fork);
}

#else

pid_t fork(void) {
    SYSCALL_FORWARD(fork);
}

#endif

pid_t waitpid(pid_t pid, int *wstatus, int options) {
    SYSCALL_FORWARD(waitpid, pid, wstatus, options);
}

int execve(const char *path, char *const argv[], char *const envp[]) {
    SYSCALL_FORWARD(execve, path, argv, envp);
}

/* memory */
void* mmap(void* addr, size_t length, int prot, int flags, int fd, off_t offset) {
    // SYSCALL_FORWARD(mmap, addr, length, prot, flags, fd, offset);
    void* ra = sys_mmap(addr, length, prot, flags, fd, offset);
    int r = (int)(unsigned long long)ra;
    if (r < 0 && r > -MAXFD) {
        errno = -r;
        return NULL;
    }
    return ra;
}

int mprotect(void* addr, size_t size, int prot) {
    SYSCALL_FORWARD(mprotect, addr, size, prot);
}

int munmap(void* addr, size_t length) {
    SYSCALL_FORWARD(munmap, addr, length);
}

/* timer */
time_t time(time_t* tloc) {
    // SYSCALL_FORWARD(time, tloc);
    time_t rt = sys_time(tloc);
    int r = (int)rt;
    if (r < 0 && r > -MAX_ERRNO) {
        errno = -r;
        return -1;
    }
    return rt;
}

/* network */
// int socket(int domain, int type, int protocol) {
//     SOCKET_FORWARD(socket(domain, type, protocol))
// }

// int accept(int sockfd, struct sockaddr* addr, socklen_t* addrlen) {
//     SOCKET_FORWARD(accept(sockfd, addr, addrlen))
// }

// int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen) {
//     SOCKET_FORWARD(bind(sockfd, addr, addrlen));
// }

// int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen) {
//     SOCKET_FORWARD(connect(sockfd, addr, addrlen));
// }

// int getpeername(int sockfd, struct sockaddr* addr, socklen_t* addrlen) {
//     SOCKET_FORWARD(getpeername(sockfd, addr, addrlen))
// }

// int getsockname(int sockfd, struct sockaddr *restrict addr, socklen_t *restrict addrlen) {
//     SOCKET_FORWARD(getsockname(sockfd, addr, addrlen));
// }

// int getsockopt(int sockfd, int level, int optname, void* optval, socklen_t *restrict optlen) {
//     SOCKET_FORWARD(getsockopt(sockfd, level, optname, optval, optlen))
// }

// int setsockopt(int sockfd, int level, int optname, const void* optval, socklen_t optlen) {
//     SOCKET_FORWARD(setsockopt(sockfd, level, optname, optval, optlen))
// }

// int listen(int sockfd, int backlog) {
//     SOCKET_FORWARD(listen(sockfd, backlog));
// }

// size_t recv(int sockfd, void* buf, size_t size, int flags) {
//     SOCKET_FORWARD(recv(sockfd, buf, size, flags))
// }

// size_t recvfrom(int sockfd, void* buf, size_t size, int flags, struct sockaddr* src_addr, socklen_t * addrlen) {
//     SOCKET_FORWARD(recvfrom(sockfd, buf, size, flags, src_addr, addrlen))
// }

// size_t recvmsg(int sockfd, struct msghdr *msg, int flags) {
//     SOCKET_FORWARD(recvmsg(sockfd, msg, flags))
// }

// size_t send(int sockfd, const void* buf, size_t size, int flags) {
//     SOCKET_FORWARD(send(sockfd, buf, size, flags))
// }

// size_t sendto(int sockfd, const void* buf, size_t size, int flags, const struct sockaddr *dest_addr, socklen_t addrlen) {
//     SOCKET_FORWARD(sendto(sockfd, buf, size, flags, dest_addr, addrlen));
// }

// size_t sendmsg(int sockfd, const struct msghdr *msg, int flags) {
//     SOCKET_FORWARD(sendmsg(sockfd, msg, flags))
// }
