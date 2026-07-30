#include "linux_syscall.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <winsock2.h>
#include <winsock.h>
#include <Windows.h>

#include "../utils/win32.h"
#include "../utils/error.h"

#define _TRANSERR(Err) RtlWin32ErrorToPosix(Err)

static inline void RtlWSAStartUpIfNeed() {
    static BOOL Started;
    if (!Started) {
        WSADATA wsa;
        WSAStartup(MAKEWORD(2, 2), &wsa);
        Started = TRUE;
    }
}

#define SOCKET_FORWARD(Expr) \
    int r = Expr; \
    if (r < 0) { \
        return -WSAGetLastError();\
    } \
    return r;

#define SOCKET_SIZET_FORWARD(Expr) \
    ssize_t r = Expr; \
    if (r < 0) { \
        return (ssize_t)-WSAGetLastError();\
    } \
    return r;

int sys_socket(int domain, int type, int protocol) {
    RtlWSAStartUpIfNeed();
    SOCKET_FORWARD(socket(domain, type, protocol))
}

int sys_accept(int sockfd, struct sockaddr* addr, socklen_t* addrlen) {
    SOCKET_FORWARD(accept(sockfd, addr, addrlen))
}

int sys_bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen) {
    SOCKET_FORWARD(bind(sockfd, addr, addrlen));
}

int sys_connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen) {
    SOCKET_FORWARD(connect(sockfd, addr, addrlen));
}

int sys_getpeername(int sockfd, struct sockaddr* addr, socklen_t* addrlen) {
    SOCKET_FORWARD(getpeername(sockfd, addr, addrlen))
}

int sys_getsockname(int sockfd, struct sockaddr *restrict addr, socklen_t *restrict addrlen) {
    SOCKET_FORWARD(getsockname(sockfd, addr, addrlen));
}

int sys_getsockopt(int sockfd, int level, int optname, void* optval, socklen_t *restrict optlen) {
    SOCKET_FORWARD(getsockopt(sockfd, level, optname, optval, optlen))
}

int sys_setsockopt(int sockfd, int level, int optname, const void* optval, socklen_t optlen) {
    SOCKET_FORWARD(setsockopt(sockfd, level, optname, optval, optlen))
}

int sys_listen(int sockfd, int backlog) {
    SOCKET_FORWARD(listen(sockfd, backlog));
}

size_t sys_recv(int sockfd, void* buf, size_t size, int flags) {
    SOCKET_SIZET_FORWARD(recv(sockfd, buf, size, flags))
}

size_t sys_recvfrom(int sockfd, void* buf, size_t size, int flags, struct sockaddr* src_addr, socklen_t * addrlen) {
    SOCKET_SIZET_FORWARD(recvfrom(sockfd, buf, size, flags, src_addr, addrlen))
}

size_t sys_recvmsg(int sockfd, struct msghdr *msg, int flags) {
    return (size_t)-_TRANSERR(ERROR_NOT_SUPPORTED);
}

size_t sys_send(int sockfd, const void* buf, size_t size, int flags) {
    SOCKET_SIZET_FORWARD(send(sockfd, buf, size, flags))
}

size_t sys_sendto(int sockfd, const void* buf, size_t size, int flags, const struct sockaddr *dest_addr, socklen_t addrlen) {
    SOCKET_SIZET_FORWARD(sendto(sockfd, buf, size, flags, dest_addr, addrlen));
}

size_t sys_sendmsg(int sockfd, const struct msghdr *msg, int flags) {
    return (size_t)-_TRANSERR(ERROR_NOT_SUPPORTED);
}

#endif