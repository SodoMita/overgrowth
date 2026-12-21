# Phases

P0 Recon (done 2026-12-20)
  - Engine: SDL2 (57 files), Bullet in 27 files (Source/Physics/bullet*.{cpp,h} + editors +
    scenegraph + terrainobject + hotspot + riggedobject + skeleton + ascollisions + sound),
    GTK2 only in Source/Internal/dialogues.cpp (file chooser), SDL_net only in
    Source/Network/Basic/basic_net_framework.cpp + engine.cpp init/quit.
  - Build: Projects/CMakeLists.txt (1579 lines) builds vendored subprojects
    (bullet3-2.89, angelscript 2.32, glad, freetype, zstd, crunch, recast, binn, murmurhash3,
    minizip, triangle) and the Overgrowth executable; links SDL2, SDL2_net, openal, vorbis,
    vorbis, ogg, GL, pthread, bz2, png, jpeg, z, dl, GTK2.
  - Repo Data/ = GLSL shaders + Scripts + manifests only; no retail art/levels.

P1 Build prerequisites
  1. box3d static lib (cmake, -DBOX3D_* off samples)            -> plans/02_box3d.md
  2. SDLop static lib (SDLop_BUILD_EXAMPLES/TESTS/BENCH=OFF)    -> plans/03_sdlop.md
  3. openal-soft from source (null backend, no ALSA/Pulse)      -> plans/04_audio_gtk_net.md
  4. GTK file dialogs -> SDL3 SDL_ShowOpenFileDialog/Save, or stub
  5. SDL_net -> tiny BSD-socket shim implementing the 8 SDLNet_* entry points used

P2 Engine port
  A. SDL2 -> SDLop/SDL3 (full)                                  -> plans/05_sdl_migration.md
  B. Bullet -> box3d                                            -> plans/06_bullet_box3d.md

P3 Build + run
  - cmake configure over Projects/, fix compile errors in order
  - run under Xvfb, boot to Edit Mode with the mod as data source  -> plans/07_run_editor.md

P4 Editor use
  - open sugardrop levels, move/rotate/scale objects, sky params, save -> plans/08_editor_use.md
