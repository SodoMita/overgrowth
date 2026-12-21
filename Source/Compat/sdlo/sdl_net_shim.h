// sdl_net_shim.h -- minimal SDL_net replacement for the SDLop port.
// SDLop implements windowing + input only; SDL_net is not part of it. The
// engine only uses SDL_net for the optional network framework (asnetwork.cpp,
// basic_net_framework.cpp) and two init/quit calls in engine.cpp. This shim
// implements those entry points over BSD sockets so the code keeps compiling
// and linking; offline/single-player use never opens a socket.
#pragma once

#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_error.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _SDLNet_SocketSet* SDLNet_SocketSet;

typedef struct {
    Uint32 host;   // network byte order
    Uint16 port;   // network byte order
} IPaddress;

typedef struct SDLNet_Socket {
    int fd;
    int _ready_flag;
} SDLNet_Socket;

// SDL_net has TCPsocket == SDLNet_GenericSocket*; the engine relies on that
// (it passes TCPsocket values where SDLNet_GenericSocket is expected and
// casts between the two), so keep both names for the same pointer type.
typedef SDLNet_Socket* TCPsocket;
typedef SDLNet_Socket* SDLNet_GenericSocket;

int SDLNet_Init(void);
void SDLNet_Quit(void);
const char* SDLNet_GetError(void);
SDLNet_SocketSet SDLNet_AllocSocketSet(int maxsockets);
int SDLNet_AddSocket(SDLNet_SocketSet set, SDLNet_GenericSocket sock);
int SDLNet_DelSocket(SDLNet_SocketSet set, SDLNet_GenericSocket sock);
void SDLNet_FreeSocketSet(SDLNet_SocketSet set);
int SDLNet_CheckSockets(SDLNet_SocketSet set, Uint32 timeout);
int SDLNet_SocketReady(SDLNet_GenericSocket sock);
int SDLNet_ResolveHost(IPaddress* address, const char* host, Uint16 port);
TCPsocket SDLNet_TCP_Open(IPaddress* ip);
TCPsocket SDLNet_TCP_Accept(TCPsocket server);
int SDLNet_TCP_Recv(TCPsocket sock, void* data, int maxlen);
int SDLNet_TCP_Send(TCPsocket sock, const void* data, int len);
void SDLNet_TCP_Close(TCPsocket sock);

#ifdef __cplusplus
}
#endif
