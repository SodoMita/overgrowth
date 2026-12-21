# OpenAL / GTK / SDL_net gaps

* OpenAL: NOT installed, no dev headers. Options:
    (a) fetch+build openal-soft from github (kcat/openal-soft) with null backend;
    (b) hand-written stub lib if the engine's Sound code only needs a linkable AL/ALC surface.
* GTK: DONE (2026-12-21). Only Source/Internal/dialogues.cpp (open/save file chooser) plus
    Source/Wrappers/linux_gtk.h; moved GTK2 -> GTK3, because every call the wrapper makes
    (gtk_file_chooser_dialog_new, gtk_dialog_run, gtk_file_chooser_get_filename,
    gtk_file_chooser_set_current_folder, gtk_events_pending/gtk_main_iteration, gtk_init_check)
    still exists, undeprecated, in GTK 3.24. What changed:
      - Projects/CMakeLists.txt: PKG_CHECK_MODULES(GTK2 gtk+-2.0) -> gtk+-3.0 (variable names
        stay GTK2_* so the rest of the file is untouched); the FIND_PACKAGE(GTK2) fallback
        (which fails against the sysroot) is now a FATAL_ERROR on missing pkg-config.
      - dialogues.cpp: GTK_STOCK_CANCEL/OPEN/SAVE -> "_Cancel"/"_Open"/"_Save" labels;
        the extension list (previously parsed then ignored on Linux) is now a GtkFileFilter;
        the snprintf-truncation check that used to be clobbered by a following `err = NO_ERR`
        is now a CopyResultPath() helper that actually returns USER_BUFFER_TOO_SMALL.
      - sysroot: libgtk-3-dev closure = 314 pkgs / ~601 MiB installed (gtk2 was 228 / 347).
        GTK3 also needs a compiled GSettings schema at runtime: gsettings-desktop-schemas +
        libglib2.0-bin, then `glib-compile-schemas sysroot/usr/share/glib-2.0/schemas`
        (without it GTK aborts with "No GSettings schemas are installed on the system").
        Run with GSETTINGS_SCHEMA_DIR=<sysroot>/usr/share/glib-2.0/schemas.
    Verified: dialogues.cpp.o compiles clean (-Wall) against gtk+-3.0 3.24.49; a harness
    linked to that object and to Build/og/lib{OvergrowthCompat,OvergrowthLogging}.a drives
    Dialog::readFile/writeFile on Xvfb :77 -> cancel returns NO_SELECTION, accept returns
    NO_ERR with the picked path (screenshot in shots/gtk3_dialog.png).
    GTK4 was evaluated and rejected: gtk_dialog_run() and gtk_file_chooser_get_filename() are
    gone there and GtkFileDialog is async-only, which would force the 19 blocking Dialog::
    call sites (9 inside ImGui draw code) to be restructured. ImGui-based picker: same async
    problem plus a whole file-browser widget to write; worth revisiting if GTK is to be dropped.
* SDL_net: only Source/Network/Basic/basic_net_framework.{cpp,h} + 2 calls in engine.cpp.
    Not needed for single-player editor. Replace with a small POSIX-socket shim.

Status: OpenAL done, GTK done (GTK3, 2026-12-21), SDL_net shim done
