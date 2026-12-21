# Build notes (running log)

## Sysroot (no root on this box)
* apt unusable (unprivileged; /var/lib/apt/lists not writable). Downloaded trixie Packages index
  and wrote debs/fetch.py: resolves Depends and unpacks .deb payloads into sysroot/ (rootless).
* sysroot/ now has: X11/xcb/xkbcommon/EGL/GL dev headers+pc files, GTK2, OpenAL, ogg/vorbis, alsa/pulse.
* env.sh at /home/user/overgrowth-engine/env.sh sets PKG_CONFIG_LIBDIR/PATH, CPATH/LIBRARY_PATH.
  Use: `cd /home/user/overgrowth-engine && . ./env.sh && ...`
* debs/fetch.py <pkg...> adds more packages.

## Built so far
* box3d: out/box3d/src/libbox3d.a  (Release, samples/tests off)
* sdlop: out/sdlop/libsdlop.a + libSDLop.so (Release, tests/examples off; SDL_WAYLAND/KMSDRM/FBDEV/VULKAN off)
* smoke test out/smoke/t on Xvfb :77 -> driver=x11 gl=ok

## Next
* Configure Overgrowth cmake with -DAUX_DATA=/home/user/sugardrop-saga/mod (the mod is the "installed game" data dir)
  from out/og via `cmake ../../og/Projects`.
* CMake edits required: FIND_PACKAGE(SDL2/SDL2NET) -> SDLop; Bullet targets -> box3d; GTK2 optional.
