// SDL_compat2.h -- SDL2 -> SDLop (SDL 3.4 API) compatibility layer for the Overgrowth engine.
// Added for the SDLop port (2026-12-20).  Engine sources keep their SDL2-era
// includes (<SDL.h>, <SDL_keycode.h>, ...); the headers in this directory map
// those names onto this file.
#pragma once

#ifndef SDL_ENABLE_OLD_NAMES
#define SDL_ENABLE_OLD_NAMES 1
#endif

#include <SDL3/SDL.h>

#include <stdbool.h>
#include <string.h>

// SDL2's SDL_RWops is SDL3's SDL_IOStream (opaque).  SDLop ships no SDL_iostream
// implementation, so the only engine user (gamecontrollerdb loading in
// input.cpp) goes through SDLO_AddGamepadMappingsFromFile below instead.
typedef struct SDL_IOStream SDL_RWops;

// ---------------------------------------------------------------------------
// SDL2 event types the engine still matches on
// ---------------------------------------------------------------------------
#ifndef SDL_WINDOWEVENT
#define SDL_WINDOWEVENT SDL_EVENT_WINDOW_FIRST
#endif

// SDL2's SDL_Keysym { scancode, sym, mod }.  SDL3 folded it into SDL_KeyboardEvent
// (scancode/key/mod/down/repeat).  keyboard.h / keycommands.h pass SDL_Keysym
// around, so keep the SDL2 struct and convert at the event boundary.
#ifndef SDLO_HAVE_KEYSYM
#define SDLO_HAVE_KEYSYM 1
typedef struct SDL_Keysym {
    SDL_Scancode scancode;
    SDL_Keycode sym;
    Uint16 mod;
    Uint32 unused;
} SDL_Keysym;
#endif

// ---------------------------------------------------------------------------
// SDL2 gamepad binding descriptor.  SDL3 renamed it SDL_GamepadBinding and
// changed its layout (input_type/input.* / output_type/output.*).
// The engine keeps the SDL2 name and shape; SDLO_GetGamepadBindings() converts.
// ---------------------------------------------------------------------------
typedef struct SDL_GameControllerButtonBind {
    int bindType;   // SDL_CONTROLLER_BINDTYPE_* (oldnames -> SDL_GAMEPAD_BINDTYPE_*)
    union {
        int button;
        int axis;
        struct { int hat; int hat_mask; } hat;
    } value;
} SDL_GameControllerButtonBind;

// SDL2 SDL_PRESSED / SDL_RELEASED (SDL3 only has bool `down` in joy events)
#ifndef SDL_PRESSED
#define SDL_PRESSED  1
#define SDL_RELEASED 0
#endif

// ---------------------------------------------------------------------------
// SDL2 constants/helpers SDL3 dropped
// ---------------------------------------------------------------------------
// SDL2 SDL_ShowCursor(toggle): EN/DISABLE/QUERY, returns 0 or 1.
#ifndef SDL_QUERY
#define SDL_QUERY   -1
#define SDL_IGNORE   0
#define SDL_DISABLE  0
#define SDL_ENABLE   1
#endif

// SDL2 used integer display indices; SDL3 uses SDL_DisplayID.
static inline SDL_DisplayID SDLO_DisplayID(int monitor_index) {
    if (monitor_index <= 0) return SDL_GetPrimaryDisplay();
    int count = 0;
    SDL_DisplayID* ids = SDL_GetDisplays(&count);
    SDL_DisplayID id = 0;
    if (ids && monitor_index < count) id = ids[monitor_index];
    SDL_free(ids);
    return id ? id : SDL_GetPrimaryDisplay();
}
static inline int SDLO_NumDisplays(void) {
    int count = 0;
    SDL_DisplayID* ids = SDL_GetDisplays(&count);
    SDL_free(ids);
    return count;
}

// SDL2: SDL_Keysym from an SDL_Event keyboard field
static inline SDL_Keysym SDLO_KeysymFromEvent(const SDL_KeyboardEvent* k) {
    SDL_Keysym ks;
    ks.scancode = k->scancode;
    ks.sym = k->key;
    ks.mod = (Uint16)k->mod;
    ks.unused = 0;
    return ks;
}

// SDL2: SDL_GameControllerGetBindForAxis/Button() returned one binding per
// axis/button.  SDL3: SDL_GetGamepadBindings(gamepad, &count) returns a single
// array of SDL_GamepadBinding (input -> output).  SDLO_GetGamepadBindings()
// returns the SDL2-shaped table: axis slots at [0, SDL_GAMEPAD_AXIS_COUNT),
// button slots at [SDL_GAMEPAD_AXIS_COUNT, ...), all SDL_CONTROLLER_BINDTYPE_*.
typedef struct SDLO_GamepadBindingTable {
    SDL_GameControllerButtonBind* entries;
    int count;
} SDLO_GamepadBindingTable;

static inline SDL_GameControllerButtonBind SDLO_GamepadBindingToSDL2(const SDL_GamepadBinding* b) {
    SDL_GameControllerButtonBind out;
    out.bindType = SDL_CONTROLLER_BINDTYPE_NONE;
    out.value.axis = 0;
    if (!b) return out;
    switch (b->input_type) {
        case SDL_GAMEPAD_BINDTYPE_BUTTON:
            out.bindType = SDL_CONTROLLER_BINDTYPE_BUTTON;
            out.value.button = b->input.button;
            break;
        case SDL_GAMEPAD_BINDTYPE_AXIS:
            out.bindType = SDL_CONTROLLER_BINDTYPE_AXIS;
            out.value.axis = b->input.axis.axis;
            break;
        case SDL_GAMEPAD_BINDTYPE_HAT:
            out.bindType = SDL_CONTROLLER_BINDTYPE_HAT;
            out.value.hat.hat = b->input.hat.hat;
            out.value.hat.hat_mask = b->input.hat.hat_mask;
            break;
        default:
            break;
    }
    return out;
}

static inline void SDLO_GetGamepadBindingTable(SDL_Gamepad* gamepad, SDLO_GamepadBindingTable* out) {
    out->entries = NULL;
    out->count = 0;
    int n = 0;
    SDL_GamepadBinding** binds = SDL_GetGamepadBindings(gamepad, &n);
    int total = SDL_GAMEPAD_AXIS_COUNT + SDL_GAMEPAD_BUTTON_COUNT;
    SDL_GameControllerButtonBind* e = (SDL_GameControllerButtonBind*)SDL_calloc((size_t)total, sizeof(SDL_GameControllerButtonBind));
    if (!e) { if (binds) SDL_free(binds); return; }
    for (int i = 0; i < total; ++i) { e[i].bindType = SDL_CONTROLLER_BINDTYPE_NONE; e[i].value.axis = 0; }
    for (int i = 0; i < n; ++i) {
        const SDL_GamepadBinding* b = binds[i];
        if (!b) continue;
        if (b->output_type == SDL_GAMEPAD_BINDTYPE_AXIS) {
            int ax = (int)b->output.axis.axis;
            if (ax >= 0 && ax < SDL_GAMEPAD_AXIS_COUNT) e[ax] = SDLO_GamepadBindingToSDL2(b);
        } else if (b->output_type == SDL_GAMEPAD_BINDTYPE_BUTTON) {
            int bt = (int)b->output.button;
            if (bt >= 0 && bt < SDL_GAMEPAD_BUTTON_COUNT) e[SDL_GAMEPAD_AXIS_COUNT + bt] = SDLO_GamepadBindingToSDL2(b);
        }
    }
    if (binds) SDL_free(binds);
    out->entries = e;
    out->count = total;
}

static inline void SDLO_FreeGamepadBindingTable(SDLO_GamepadBindingTable* t) {
    if (t->entries) { SDL_free(t->entries); t->entries = NULL; }
    t->count = 0;
}

// SDL2 scancodes that SDL3 dropped (multimedia / consumer keys).
// They are kept so the engine's scancode<->string tables still compile; they
// never arrive from SDL3 (SDL3 has SDL_SCANCODE_APPLICATION, SLEEP, AC_* etc.).
#ifndef SDL_SCANCODE_WWW
#define SDL_SCANCODE_WWW        SDL_SCANCODE_UNKNOWN
#define SDL_SCANCODE_MAIL       SDL_SCANCODE_UNKNOWN
#define SDL_SCANCODE_CALCULATOR SDL_SCANCODE_UNKNOWN
#define SDL_SCANCODE_COMPUTER   SDL_SCANCODE_UNKNOWN
#define SDL_SCANCODE_BRIGHTNESSDOWN SDL_SCANCODE_UNKNOWN
#define SDL_SCANCODE_BRIGHTNESSUP   SDL_SCANCODE_UNKNOWN
#define SDL_SCANCODE_DISPLAYSWITCH  SDL_SCANCODE_UNKNOWN
#define SDL_SCANCODE_KBDILLUMTOGGLE SDL_SCANCODE_UNKNOWN
#define SDL_SCANCODE_KBDILLUMDOWN   SDL_SCANCODE_UNKNOWN
#define SDL_SCANCODE_KBDILLUMUP     SDL_SCANCODE_UNKNOWN
#define SDL_SCANCODE_APP1 SDL_SCANCODE_UNKNOWN
#define SDL_SCANCODE_APP2 SDL_SCANCODE_UNKNOWN
#endif
#ifndef SDLK_WWW
#define SDLK_WWW        SDLK_UNKNOWN
#define SDLK_MAIL       SDLK_UNKNOWN
#define SDLK_CALCULATOR SDLK_UNKNOWN
#define SDLK_COMPUTER   SDLK_UNKNOWN
#define SDLK_BRIGHTNESSDOWN SDLK_UNKNOWN
#define SDLK_BRIGHTNESSUP   SDLK_UNKNOWN
#define SDLK_DISPLAYSWITCH  SDLK_UNKNOWN
#define SDLK_KBDILLUMTOGGLE SDLK_UNKNOWN
#define SDLK_KBDILLUMDOWN   SDLK_UNKNOWN
#define SDLK_KBDILLUMUP     SDLK_UNKNOWN
#endif

// ---------------------------------------------------------------------------
// SDL2 -> SDL3 function adapters used by the engine (names that either vanished
// from SDL3 or changed enough that a macro would not do).
// ---------------------------------------------------------------------------
#ifdef __cplusplus
extern "C" {
#endif

// SDL_ShowCursor(int toggle) -> 0/1
static inline int SDLO_ShowCursor(int toggle) {
    if (toggle == SDL_QUERY) return SDL_CursorVisible() ? 1 : 0;
    if (SDL_CursorVisible() != (toggle == SDL_ENABLE)) SDL_ShowCursor();
    return SDL_CursorVisible() ? 1 : 0;
}

// SDL2 SDL_SetRelativeMouseMode(int) -> SDL3 (window, bool)
static inline int SDLO_SetRelativeMouseMode(SDL_Window* window, int enabled) {
    (void)window;
    return SDL_SetWindowRelativeMouseMode(window, enabled != 0) ? 0 : -1;
}

// SDL2 SDL_GL_GetDrawableSize(window, &w, &h) -> SDL3 SDL_GetWindowSizeInPixels
static inline void SDLO_GL_GetDrawableSize(SDL_Window* window, int* w, int* h) {
    SDL_GetWindowSizeInPixels(window, w, h);
}

// SDL2 SDL_GL_DeleteContext -> SDL_GL_DestroyContext
static inline void SDLO_GL_DeleteContext(void* ctx) {
    SDL_GL_DestroyContext((SDL_GLContext)ctx);
}

// SDL2 SDL_VideoInit(const char* name): SDL3 dropped it (SDL_InitSubSystem covers it)
static inline int SDLO_VideoInit(const char* driver) {
    (void)driver;
    return SDL_InitSubSystem(SDL_INIT_VIDEO) ? 0 : -1;
}

// SDL2 SDL_GetWindowWMInfo: no SDL3 equivalent (imgui_impl_sdl_gl3.cpp needs
// window handle for cursor clipping; we expose the native handles SDL gives us).
// The function is intentionally not provided: see imgui_impl_sdl_gl3.cpp.

// SDL2 SDL_GameControllerAddMappingsFromRW(SDL_RWops*, int): SDLop has no
// SDL_iostream implementation, so give the engine a file-based shim.
static inline int SDLO_AddGamepadMappingsFromFile(const char* path) {
    return (int)SDL_AddGamepadMappingsFromFile(path);
}

// SDL2 SDL_NumJoysticks / SDL_JoystickNameForIndex / SDL_GameControllerNameForIndex /
// SDL_JoystickOpen / SDL_IsGameController(index) -> SDL3 by instance id.
static inline int SDLO_AddGamepadMappingFromBuffer(const void* data, int size) {
    // SDL_AddGamepadMapping takes a single mapping line; feed line by line.
    const char* p = (const char*)data;
    const char* end = p + size;
    int added = 0;
    while (p < end) {
        const char* nl = (const char*)memchr(p, '\n', (size_t)(end - p));
        size_t len = nl ? (size_t)(nl - p) : (size_t)(end - p);
        if (len > 0) {
            char line[1024];
            size_t copy = len < sizeof(line) - 1 ? len : sizeof(line) - 1;
            memcpy(line, p, copy);
            line[copy] = '\0';
            if (line[0] != '#' && (memchr(line, ':', copy) != NULL)) {
                if (SDL_AddGamepadMapping(line) >= 0) added++;
            } else if (line[0] == '#') {
                added++;  // SDL counts comment lines too in AddGamepadMappingsFromIO
            }
        }
        if (!nl) break;
        p = nl + 1;
    }
    return added;
}

#ifdef __cplusplus
}
#endif
