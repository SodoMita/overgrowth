# Build state (running)

## Configure (working)
out/og configured from og/Projects with:
  -DCMAKE_BUILD_TYPE=Release -DAUX_DATA=/home/user/sugardrop-saga/mod -DBUILD_OGDA=OFF -DBREAKPAD=OFF -DENABLE_GUI=ON
(plus env.sh: PKG_CONFIG_LIBDIR/CPATH/LIBRARY_PATH pointing at sysroot/)

CMake edits in og/Projects/CMakeLists.txt (marked "SDLop port (2026-12-20)"):
  * FIND_PACKAGE(SDL2/SDL2NET) -> SDLop library found in ../../out/sdlop/libsdlop.a,
    include dir ../../sdlop/include; SDL2_LIBRARY/SDL2_INCLUDE_DIR variables reused.
  * include dir Source/Compat/sdlo added (SOC: SDL2 header names -> SDL3/SDLop).
  * LINUX link libs: SDL2 -> ${SDLOP_LIBRARY}, SDL2_net dropped; sdl_net_shim.c added to Overgrowth.
  * GTK2 no longer REQUIRED; OpenAL found from sysroot.
  * Note: GTK2 was still "not found" by CMake (needs GTK2_* cache vars or FindGTK2 hints);
    can hard-code sysroot paths later or leave optional.

## Compat layer added (og/Source/Compat/sdlo/)
  SDL_compat2.h   : includes SDL3/SDL.h with SDL_ENABLE_OLD_NAMES; shims for
                    ShowCursor(int), CreateWindow(title,x,y,w,h,flags), GL_GetDrawableSize,
                    StartTextInput()/StopTextInput() (no-arg), SetWindowGrab, SDL_WINDOWEVENT.
  SDL_*.h         : thin wrappers so '#include <SDL.h>' etc resolve here (compat dir precedes SDL headers).
  SDL_net.h + sdl_net_shim.{h,c} : BSD-socket implementation of SDLNet_* used by asnetwork.cpp /
                    basic_net_framework.cpp / engine.cpp.

## Compile (in progress)
make -j2 -k Overgrowth launched in background; log /tmp/og_build1.log. At ~52% building deps (imgui
is slow with -O3). Status at last check: still running, 0 errors so far (engine sources not reached yet).

## OOM note
-j2 hit the container's global OOM killer on implot_items.cpp (cc1plus 827 MB rss). Switched the
build to `-j1` (log /tmp/og_build3.log). Release flags overridden in cache to -O1 to keep cc1plus
memory low. For quick iteration on syntax errors, a 4-line dummy `Libraries/imgui-1.85/implot_items.dummy`
is NOT used; instead tweak/recompile single objects with `make <target>.o` as needed.
