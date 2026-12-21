# OpenAL / GTK / SDL_net gaps

* OpenAL: NOT installed, no dev headers. Options:
    (a) fetch+build openal-soft from github (kcat/openal-soft) with null backend;
    (b) hand-written stub lib if the engine's Sound code only needs a linkable AL/ALC surface.
* GTK2: only Source/Internal/dialogues.cpp (5 gtk_* functions for open/save file chooser).
    Replace with #ifdef'd SDL3 SDL_ShowOpenFileDialog/SDL_ShowSaveFileDialog (check SDLop's
    SDL_dialog.h implementation) or a stub returning an empty path.
* SDL_net: only Source/Network/Basic/basic_net_framework.{cpp,h} + 2 calls in engine.cpp.
    Not needed for single-player editor. Replace with a small POSIX-socket shim.

Status: TODO
