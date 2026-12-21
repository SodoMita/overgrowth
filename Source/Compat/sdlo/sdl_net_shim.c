// sdl_net_shim.c -- see sdl_net_shim.h
#include "sdl_net_shim.h"

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <poll.h>

#define SHIM_MAXSOCK 256

struct _SDLNet_SocketSet {
    int maxsockets;
    int numused;
    SDLNet_Socket* sockets[SHIM_MAXSOCK];
};

static char g_err[256] = "";

const char* SDLNet_GetError(void) { return g_err; }
static void set_err(const char* s) { strncpy(g_err, s ? s : "", sizeof(g_err) - 1); g_err[sizeof(g_err) - 1] = 0; }

int SDLNet_Init(void) { return 0; }
void SDLNet_Quit(void) {}

SDLNet_SocketSet SDLNet_AllocSocketSet(int maxsockets) {
    if (maxsockets <= 0 || maxsockets > SHIM_MAXSOCK) return NULL;
    struct _SDLNet_SocketSet* s = (struct _SDLNet_SocketSet*)calloc(1, sizeof(*s));
    if (!s) return NULL;
    s->maxsockets = maxsockets;
    return s;
}
int SDLNet_AddSocket(SDLNet_SocketSet set, SDLNet_GenericSocket sock) {
    if (!set || !sock) return -1;
    if (set->numused >= set->maxsockets) return -1;
    set->sockets[set->numused++] = sock;
    return set->numused - 1;
}
int SDLNet_DelSocket(SDLNet_SocketSet set, SDLNet_GenericSocket sock) {
    if (!set || !sock) return -1;
    for (int i = 0; i < set->numused; i++) {
        if (set->sockets[i] == sock) {
            memmove(&set->sockets[i], &set->sockets[i + 1], (size_t)(set->numused - i - 1) * sizeof(SDLNet_Socket*));
            set->numused--;
            return 0;
        }
    }
    return -1;
}
void SDLNet_FreeSocketSet(SDLNet_SocketSet set) {
    if (!set) return;
    free(set);
}
int SDLNet_CheckSockets(SDLNet_SocketSet set, Uint32 timeout) {
    if (!set) return -1;
    struct pollfd pfds[SHIM_MAXSOCK];
    int n = set->numused;
    for (int i = 0; i < n; i++) {
        pfds[i].fd = set->sockets[i]->fd;
        pfds[i].events = POLLIN;
        pfds[i].revents = 0;
        set->sockets[i]->_ready_flag = 0;
    }
    int r = poll(pfds, (nfds_t)n, timeout == 0 ? 0 : (int)timeout);
    if (r < 0) { set_err("poll failed"); return -1; }
    int ready = 0;
    for (int i = 0; i < n; i++) {
        if (pfds[i].revents & (POLLIN | POLLERR | POLLHUP)) { set->sockets[i]->_ready_flag = 1; ready++; }
    }
    return ready;
}
int SDLNet_SocketReady(SDLNet_GenericSocket sock) {
    if (!sock) return 0;
    SDLNet_Socket* s = sock;
    if (s->_ready_flag) { s->_ready_flag = 0; return 1; }
    return 0;
}
int SDLNet_ResolveHost(IPaddress* address, const char* host, Uint16 port) {
    if (!address) return -1;
    address->port = htons(port);
    if (!host) { address->host = INADDR_ANY; return 0; }
    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, NULL, &hints, &res) != 0 || !res) { set_err("resolve failed"); return -1; }
    address->host = ((struct sockaddr_in*)res->ai_addr)->sin_addr.s_addr;
    freeaddrinfo(res);
    return 0;
}
TCPsocket SDLNet_TCP_Open(IPaddress* ip) {
    if (!ip) return NULL;
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { set_err("socket failed"); return NULL; }
    struct sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = ip->host;
    sa.sin_port = ip->port;
    if (connect(fd, (struct sockaddr*)&sa, sizeof(sa)) < 0) { close(fd); set_err("connect failed"); return NULL; }
    int one = 1; setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
    SDLNet_Socket* s = (SDLNet_Socket*)calloc(1, sizeof(*s));
    s->fd = fd;
    return s;
}
TCPsocket SDLNet_TCP_Accept(TCPsocket server) {
    if (!server) return NULL;
    int fd = accept(server->fd, NULL, NULL);
    if (fd < 0) return NULL;
    int one = 1; setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
    SDLNet_Socket* s = (SDLNet_Socket*)calloc(1, sizeof(*s));
    s->fd = fd;
    return s;
}
int SDLNet_TCP_Recv(TCPsocket sock, void* data, int maxlen) {
    if (!sock) return 0;
    ssize_t r = recv(sock->fd, data, (size_t)maxlen, 0);
    if (r <= 0) { set_err("recv failed"); return 0; }
    return (int)r;
}
int SDLNet_TCP_Send(TCPsocket sock, const void* data, int len) {
    if (!sock) return -1;
    ssize_t r = send(sock->fd, data, (size_t)len, 0);
    if (r < 0) { set_err("send failed"); return -1; }
    return (int)r;
}
void SDLNet_TCP_Close(TCPsocket sock) {
    if (!sock) return;
    close(sock->fd);
    free(sock);
}
