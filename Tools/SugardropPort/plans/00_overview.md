# Overgrowth engine + editor port — overview

Date started: 2026-12-20
Workspace layout (all under /home/user/overgrowth-engine):
  og/     WolfireGames/overgrowth @ main 245fe482 (sparse: Source Data Docs Projects Libraries)
  sdlop/  SodoMita/SDLop  (SDL3-ABI windowing/input library, drop-in for SDL3)
  box3d/  erincatto/box3d (3D physics engine, C17)
  plans/  these notes
  build/  out-of-tree cmake build dirs (not persisted if named 'build'!)

User's decisions (2026-12-20, round 2 — supersedes where they conflict):
  * ORDER: get the real engine compiling with SDLop and its stock Edit Mode running on a
    level FIRST; Bullet->box3d comes AFTER the editor runs.
  * DATA: no retail Overgrowth data. Create/find the data the engine needs ourselves
    (engine-format levels/objects/textures etc.); the Sugardrop mod is a throwaway
    placeholder and may or may not be used as a source.
  * DONE means: stock in-engine Edit Mode works (free camera, select/spawn/move/rotate/scale
    objects/actors/hotspots, sky editor, save level XML). Stock ImGui UI not strictly required.

User's decisions (2026-12-20, round 1):
  * Goal: build the REAL Overgrowth engine and use its in-engine Edit Mode on the
    Sugardrop Saga mod data.
  * SDL: full SDL2 -> SDLop swap (windowing, events, keyboard, gamecontroller, joystick,
    haptic; SDL_net has no SDLop equivalent -> stub/minimal).
  * Physics: Bullet -> erincatto/box3d (including ragdolls / collision world).
  * Editor target: our mod (/home/user/sugardrop-saga) as the data source.
  * apt: unavailable (no root, no writable /var/lib/apt) -> vendor/build deps from source.

Constraints of the box:
  * 2 cores, ~2 GB RAM, no swap. No sudo. Network + git + gcc 14 / cmake 3.31 available.
  * /tmp is tmpfs (small); /home/user is JuiceFS (20G).
  * Xvfb available; X11 runtime libs present, dev headers for X11 NOT present (SDLop dlopens XCB).
  * Present dev headers: zlib, libpng, libjpeg, bzip2, freetype, zstd, GL(glx only, glad vendored).
  * MISSING dev packages: SDL2, SDL2_net, GTK2, OpenAL, ogg/vorbis (ogg+vorbis + openal-soft
    exist only as windows bins or source in Libraries/).
