#ifndef CRT_SYSCALL_H
#define CRT_SYSCALL_H

#include "linux_defs.h"

/* file */
ssize_t read(int fd, char* buf, size_t count);
ssize_t write(int fd, const char* buf, size_t count);
int open(const char* filename, int flags, int mode);
int close(int fd);
off_t lseek(int fd, off_t offset, int whence);
int dup(int oldfd);
int chdir(const char *path);
char* getcwd(char *buf, unsigned long size);
int rename(const char *oldpath, const char *newpath);
int unlink(const char *path);
int chmod(const char *path, unsigned mode);
int access(const char *path, int mode);

/* process */
pid_t getpid(void);
pid_t getppid(void);
void exit(int status);
int kill(pid_t pid, int sig);
pid_t fork(void);
pid_t waitpid(pid_t pid, int *wstatus, int options);
int execve(const char *path, char *const argv[], char *const envp[]);

/* memory */
void* mmap(void* addr, size_t length, int prot, int flags, int fd, off_t offset);
int mprotect(void* addr, size_t size, int prot);
int munmap(void* addr, size_t length);

/* timer */
time_t time(time_t* tloc);

/* network */
// struct sockaddr;
// struct msghdr;
// int socket(int domain, int type, int protocol);
// int accept(int sockfd, struct sockaddr* addr, socklen_t* addrlen);
// int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
// int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
// int getpeername(int sockfd, struct sockaddr* addr, socklen_t* addrlen);
// int getsockname(int sockfd, struct sockaddr *restrict addr, socklen_t *restrict addrlen);
// int getsockopt(int sockfd, int level, int optname, void* optval, socklen_t *restrict optlen);
// int setsockopt(int sockfd, int level, int optname, const void* optval, socklen_t optlen);
// int listen(int sockfd, int backlog);
// size_t recv(int sockfd, void* buf, size_t size, int flags);
// size_t recvfrom(int sockfd, void* buf, size_t size, int flags, struct sockaddr* src_addr, socklen_t * addrlen);
// size_t recvmsg(int sockfd, struct msghdr *msg, int flags);
// size_t send(int sockfd, const void* buf, size_t size, int flags);
// size_t sendto(int sockfd, const void* buf, size_t size, int flags, const struct sockaddr *dest_addr, socklen_t addrlen);
// size_t sendmsg(int sockfd, const struct msghdr *msg, int flags);

#endif
