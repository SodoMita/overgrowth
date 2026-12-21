# SDL2 -> SDLop (SDL3 API) migration

## Decision (2026-12-20)
Write ONE compatibility header `og/Source/Compat/sdlo_compat.h` that every engine file gets via
the compiler (`-include Compat/sdlo_compat.h`) or that is `#include <SDL.h>`-shimmed, which:
  1. maps the SDL2 header names the engine includes (`<SDL.h>`, `<SDL_keycode.h>`, `<SDL_events.h>`,
     `<SDL_joystick.h>`, `<SDL_gamecontroller.h>`, `<SDL_haptic.h>`, `<SDL_assert.h>`, `<SDL_endian.h>`)
     onto SDLop's SDL3 headers (`<SDL3/SDL.h>` etc. via SDLop's include dir named `SDL3/`);
  2. `#define SDL_ENABLE_OLD_NAMES` so SDL3's oldnames aliases (SDL_CONTROLLER_* -> SDL_GAMEPAD_*, ...) work;
  3. provides the SDL2-API shims SDLop lacks, as `static inline` wrappers or small `.c` file:
       - SDL_Window type is opaque; old code uses `SDL_Window*` only -> fine.
       - SDL_CreateWindow(title,x,y,w,h,flags) (SDL2 6-arg) vs SDL3 (title,w,h,flags). Shim with a
         macro/inline `sdlo_CreateWindow2`? -> Provide `#define SDL_CreateWindow(t,x,y,w,h,f) sdlo_CreateWindow(t,w,h,f)`.
       - SDL_DisplayMode: SDL2 fields format/w/h/refreshRate vs SDL3 SDL_DisplayMode{w,h,refresh_rate_num...}
         (check SDLop's SDL_video.h) -> shim struct `SDL2_DisplayMode`? engine uses SDL_GetCurrentDisplayMode,
         SDL_GetNumDisplayModes, SDL_GetDisplayMode, SDL_GetClosestDisplayMode, SDL_SetWindowDisplayMode.
       - SDL_Event fields: SDL2 `e.key.keysym.sym/scancode/mod`, `e.motion.x/xrel`, `e.button.button`,
         `e.window.event/data1/data2`, event type constants SDL_KEYDOWN/UP, SDL_MOUSEBUTTONDOWN/UP,
         SDL_MOUSEMOTION, SDL_MOUSEWHEEL, SDL_TEXTINPUT, SDL_WINDOWEVENT, SDL_QUIT, SDL_JOY*.
         In SDL3 the union has `key.key`, `key.scancode`, `key.mod`, `motion.x/y/xrel/yrel`, `button.button`,
         `window.type/data1/data2`, and event types are SDL_EVENT_*. Options: (a) edit ~10 engine files,
         or (b) a wrap struct. Since the union member names differ (SDL2 `keysym` vs SDL3 `key`), a
         macro `#define keysym key` is not safe (SDL2 SDL_Keysym has .sym/.scancode/.mod which SDL3
         SDL_KeyboardEvent has as .key/.scancode/.mod). `#define keysym key` + `#define sym key`? messy.
         -> Decide after first compile: likely a thin `SDLO_Event` conversion in the 3 hotspots
         (input.cpp HandleEvent, imgui_impl_sdl_gl3.cpp, engine.cpp event loop).
       - SDL_GL_DeleteContext -> SDL_GL_DestroyContext; SDL_GL_GetDrawableSize -> SDL_GetWindowSizeInPixels*2?
         SDL_GL_GetDrawableSize exists in SDLop? (not in symbol list -> check header; may be inline alias)
       - SDL_GL_GetWindowWMInfo / SDL_SysWMinfo: SDL3 removed; imgui_impl_sdl_gl3.cpp uses it only to
         get X11 Display/Window for imgui? -> check what for; likely replace by SDL_GetPointerProperty
         (SDL_PROP_WINDOW_X11_DISPLAY_POINTER / SDL_PROP_WINDOW_X11_WINDOW_NUMBER) or nothing.
       - SDL_GetTicks returns Uint32 ms in SDL2; SDLop has SDL_GetTicks + SDL_GetTicksNS. Fine.
       - SDL_GL_SetSwapInterval(-1) -> SDL3 wants bool + SDL_GL_SetSwapInterval(1). Check SDLop.
       - SDL_Init(SDL_INIT_*) SDL2 returns 0 on success; SDL3 returns bool true. Check SDLop semantics.
       - SDL_net: not in SDLop -> new tiny shim `Source/Compat/sdl_net_shim.{h,c}` implementing the
         SDLNet_* symbols used by basic_net_framework.cpp (socket set, TCP open/accept/recv/send,
         ResolveHost) over POSIX sockets, or stub for single-player.
       - SDL_GameController* (SDL2) vs SDL_Gamepad* (SDL3): engine stores `SDL_Joystick* sdl_joystick`,
         `SDL_Haptic* sdl_haptic`, `std::vector<SDL_GameControllerButtonBind> gamepad_bind`;
         input.cpp uses SDL_GameControllerOpen/GetAxis/GetButton/GetBindForButton/NameForIndex.
         SDLop has SDL_OpenGamepad/GetGamepadButton/GetGamepadBindings... => adapt input.cpp/joystick code.

## Files by SDL usage (2026-12-20, lines mentioning SDL)
  keyTranslator.cpp 453 (mostly scancode table: unchanged constants), input.cpp 108, graphics.cpp 107,
  engine.cpp 56, imgui_impl_sdl_gl3.cpp 32, basic_net_framework.cpp 23, keyboard.cpp 19, keyboard.h 15,
  asnetwork.cpp 15, keycommands.cpp 14, scenegraph.cpp 11, input.h 10, sdl_util.h 8, keyTranslator.h 8,
  dimgui.cpp 8, os_dialogs_linux.cpp 6, main.cpp 5, timer.cpp 5, keycommands.h 4, mouse.cpp 3,
  stopwatch.cpp 3, vboringcontainer.cpp 3, others 1-2.
