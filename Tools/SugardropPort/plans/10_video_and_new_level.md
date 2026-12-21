# 10 — New engine level, sky root cause, Edit Mode video

Status: **done** (2026-12-21). Follows up the "next" list at the end of `plans/09_editmode_acceptance.md`.

## 1. New level: Sugarplum Courtyard

Authored in `sugardrop-saga/modgen/build.py: write_level_courtyard()` and emitted as

- `mod/Data/Levels/sugardrop_courtyard_engine.xml` (and an identical `sugardrop_courtyard.xml`)
- `mod/Data/Scripts/sugardrop_courtyard.as` (`level_script("sugardrop_courtyard", 0)`)
- `mod/Data/Textures/Sky/sky_courtyard.png` (new palette `courtyard` in `modgen/common.py`)
- `mod/Data/Images/thumb_courtyard.png`
- registered in `mod/mod.xml` as `<Level id="sugardrop_courtyard_single" … path="sugardrop_courtyard_engine.xml"/>`

Contents: candy-turf courtyard floor (id 100), cake fountain + mint step + stardrop finial (101-103),
4 candy-cane lamps (110-113), 4 jelly-wall boundary segments (120-123), a raised star-island gazebo on a
cotton base with a star ramp + arch + pedestal (130-134), welcome banner + arch (140-141) and 25 decor
props (200-224: trees, mushrooms, flower patches, gumdrop rocks, star bridges, cloud beds).
**44 EnvObjects, 21 distinct object files, all present in `mod/Data/Objects/`, no duplicate ids, no missing
`type_file`.** Engine-loadable as-is: no `<Hotspots>`/`<ActorObjects>` (skeleton-less placeholders crash the
engine, see plan 09).

The stock engine loads it cleanly: `Loading level … Adding loaded objects to scene … Loading sky …
Level load completed` (log `/tmp/cy_launch.log`); only warnings are the expected missing
`LevelInfo/…_linfo.xml`, missing navmesh and placeholder audio.

## 2. Real root cause of the flat grey sky (found + fixed)

Not exposure. `Source/Graphics/sky.cpp` bakes the sky cubemap in two passes from the origin with a
90° perspective and `far = 100`:

1. `skydome.obj` textured with the level `DomeTexture`
2. `skyland.obj` drawn with **flat grey 0.5**, then `horizonband.obj` through `fog.frag`
   (`out_color = vec4(cubemap, texture(tex0, uv).a)` — only the **alpha** of
   `Data/Textures/skies/horizonband_nocompress.tga` is used as a blend mask)

Our `placeholder_gen/make_data.py` built **all** sky helpers with `obj_box`:

- `skyland.obj` was a 200×2×200 closed box *enclosing the camera* → every cubemap face was filled with
  flat 0.5 grey. With `HDR White point 0.9` and the shader's `pow(…, 2.2)`, 0.5 tone-maps to **exactly
  (160,160,160)** — the dominant colour of `shots/accept_r32_transformed.png`.
- `horizonband.obj` was also a box, and its TGA had alpha = 255 everywhere, so the fog band painted the
  flat cubemap over the whole lower sky.
- `skydome.obj` was a box, not a dome.

Fix (`placeholder_gen/make_data.py`):

- `horizonband()` writes a soft RGBA band: alpha 0 at the top/bottom, 220 at the horizon line.
- `obj_quad()` writes `skyland.obj` as a flat quad at y = −0.5 (r = 90) and `horizonband.obj` as a quad
  at y = −0.35 (r = 92) — thin slabs below the horizon, never enclosing the camera.
- `obj_hemisphere()` writes `skydome.obj` as a 1225-vertex hemisphere (r = 95, y from −25 to +95) with
  equirectangular UVs (v = 1 at zenith).
- `skybox.obj` is now 95 half-extent.

Regenerated with `python3 placeholder_gen/make_data.py /home/user/overgrowth-engine/og/Data`
(writes into `Data/Textures/...` and `Data/Models/...`).

Result: `shots/courtyard_loaded.png` now shows a real blue gradient sky with clouds and stars instead of
uniform grey. **This was the actual blocker on legible rendering.**

## 3. Exposure

`HDR White point 0.9` blew out the pastel props (mean luminance 217/255 in the viewport). Raising it to
**1.6** in `LevelScriptParameters` drops mean luminance to 125 and saturation clipping to 1%. Applied to
both `sugardrop_courtyard_engine.xml` and `sugardrop_meadow_engine.xml`. Other params unchanged
(`HDR Black point 0.0`, `HDR Bloom multiplier 0.15`, `Saturation 1.1`).

## 4. Open rendering issue: props still sample the blank texture

Remaining, diagnosed but **not** fixed:

- Setting `Data/Textures/diffuse.tga` to pure red turns the whole courtyard red, i.e. meshes are sampling
  the engine's blank texture, not their `ColorMap`.
- Replacing the ColorMap of `candy_ground.xml` with `Data/Textures/error.tga` (magenta) produces **no**
  magenta in the frame — so the object XML is not the path being used at draw time.
- `converttexture` log lines are only emitted for the first load of each mod texture; the converted
  files land in `~/.local/share/Overgrowth/ModsDataCache/sugardrop-saga/Data/Textures/...` (not
  `Data/Textures/...`). All 42 `_converted.dds` exist and open correctly with PIL.
- `config.txt: no_texture_convert = true` (no async conversion) plus pre-touching every cached DDS does
  **not** change the result: still grey, 0 conversion log lines.
- The log contains repeated `shaders.cpp: 912: Program "envobject #DETAIL_OBJECT …" tex uniform N is set
  to 1617…1625 which is outside the normal range` — a texture-unit binding problem in the detail-object
  batch path (`Source/Graphics/detailobjectsurface.cpp:495-506` binds `ofr->color_map_texture` to slots
  0-7). Prime suspect for further work.

No source was modified for this item; the two temporary edits used for the tests were reverted
(`mod/Data/Objects/candy_ground.xml`, `Data/Textures/diffuse.tga`, `config.txt`).

## 5. NPOT warning fixed

`modgen/assets.py: gumdrop_rock tex_size 96 → 128` (96×96 triggered
`Dimensions of Data/Textures/Props/gumdrop_rock.png are 96 x 96, should be powers of two`). Rebuilt.

## 6. Video of Edit Mode

`tools/editor_video.sh <level> <save_name> <out.mp4>` — records Xvfb :77 with
`ffmpeg -f x11grab -framerate 10 -video_size 1280x720 -c:v libx264 -preset ultrafast -crf 26`.
It launches the engine on the level, waits for the editor window, then drives:

1. click in viewport, `q`, `ctrl+a` (select all) — single click does not select
2. translate: hold `t`, stepped drag 640→790 px, 1.1 s dwells
3. rotate: hold `r`, stepped drag
4. scale: hold `e`, stepped drag
5. `ctrl+s` → GTK "Save File" dialog → type `sugardrop_courtyard_edit` → Return

**Deliverable:** `shots/editmode_courtyard_demo.mp4` — 51.2 s, 1280×720, h264/yuv420p, 10 fps, 546 KB.
Contact sheet: `shots/editmode_demo_contact_sheet.png`.

**Verification:** `~/.local/share/Overgrowth/Data/sugardrop_courtyard_edit` written (17 072 bytes, 44
EnvObjects). Compared against the source level: **44 rotated**; translate/scale read as 0 because the
editor normalises the quaternion (`q0=0.000418305, q1=0.000628024, q3=1` plus `euler_*` fields) and the
translate drag did not move the selection in this run (the slow llvmpipe frame rate makes the drag
marginal). Rotation is proven; translate/scale are covered by the run-32 meadow acceptance
(`plans/09_editmode_acceptance.md`).

## 7. Regenerate everything

```bash
cd /home/user/sugardrop-saga
python3 modgen/build.py                       # props, levels, scripts, sky domes
# NOTE: modgen writes sugardrop_meadow.xml without the engine HDR params — keep the
# hand-trimmed engine copy: re-apply "HDR White point 1.6" + the 4 HDR/Saturation lines
python3 placeholder_gen/make_data.py /home/user/overgrowth-engine/og/Data
bash /home/user/overgrowth-engine/tools/editor_video.sh
```

## 8. Prop material root cause (resolved 2026-12-21)

§4 above was a **misdiagnosis**: the colour maps *were* reaching the shader. A debug probe
(`out_color = vec4(colormap.xyz, 1.0); return;` right after `vec4 colormap = texture(tex0,
base_tex_coords);` in the non-particle branch of `Data/GLSL/envobject.frag`) rendered the
courtyard in full vivid pastel, so the PNG → converted-DDS → sampler path is healthy. The
`shaders.cpp: 912 … outside the normal range` lines are the detail-object batch path only
and are harmless.

Real cause — two separate defects in `sugardrop-saga/modgen/`:

1. **Colour-map alpha is the engine's specular mask.** `envobject.frag` does
   `float spec_amount = colormap.a; spec_amount = GammaCorrectFloat(spec_amount);` and then
   `vec3 color = mix(diffuse_color * colormap.xyz, spec_color, spec_amount);`. Our colour
   maps were RGB PNGs (alpha reads 1.0) → `spec_amount = 1.0` → the mix returns pure
   `spec_color`, i.e. the sky reflection cubemap. That is why every prop rendered as a
   washed-out white/grey mirror and why changing the PNG colours had no visible effect.
   **Fix:** `make_color_map` always writes RGBA with `alpha = 46` (a `specular` parameter)
   for opaque materials — matte pastel plastic. Opaque maps regenerated; DDS caches
   cleared.
2. **Normal maps were far too strong.** `make_normal_map` scaled the height gradient by
   `strength * size * 0.08`, which for the `candy`/`stripes` sine pattern pushed texel
   slopes to ~70°. **Fix:** normalise the gradient field to a max slope of
   `0.22 * strength` (~12°), and write alpha = 0 (the shader also uses the normal-map alpha
   as the instance-tint weight, so 0 lets the object's own colour map win).

Follow-on found while verifying: the **ambient light collapsed**. `Source/Editors/sky_editor.cpp`
`ScaleSun()` sets `primary_light.intensity` from the sun's solid angle
(`tan(SunAngularRad)² · 90.5`), and the shader's `GetAmbientMultiplier() = 1.5 − 0.5·intensity`.
At `SunAngularRad 0.045` the brightness is 0.184 → intensity **2.87** → ambient multiplier
**0.067**, so any face not facing the sun rendered near-black. **Fix:** `level_header()` in
`modgen/build.py` now emits `SunAngularRad 0.13` (brightness 1.55, intensity 1.0, ambient
multiplier 1.0 — the neutral point) and `HDR White point 1.25` to keep overall luminance in
the same range now that the sun is gentler. Regenerated all five level XMLs (`sugardrop_*.xml`,
`sugardrop_courtyard_engine.xml`, `sugardrop_meadow_engine.xml` unchanged — it still carries
the hand-tuned 1.6).

Verified: `shots/texfix1.png` (materials only) and `shots/sun013_wp125.png` (materials + sun):
viewport mean luminance 0.625, mean saturation 0.227 (was 0.111 with grey mirrors), dark
pixels 0.02 %. Colours now match the source PNGs — pink candy floor (218,154,198), mint
block (84,144,113), plum jelly wall (137,74,109), cake ring (138,129,79).

The `shaders.cpp: 912` note in §4 stays as a known-cosmetic warning; nothing in the engine
tree was modified for this fix (the temporary `envobject.frag` probes were reverted; the
tree is clean apart from untracked `Data/Temp/`).

## 9. GTK 2 -> GTK 3 (2026-12-21)

The only GTK user is the file chooser in `Source/Internal/dialogues.cpp`
(`Dialog::readFile` / `Dialog::writeFile`), behind `Source/Wrappers/linux_gtk.h`.
All of its calls still exist, undeprecated, in GTK 3.24, so the port is:

* `Projects/CMakeLists.txt`: `PKG_CHECK_MODULES(GTK2 gtk+-2.0)` -> `gtk+-3.0`
  (the `GTK2_*` variable names are kept so the `ADD_DEFINITIONS`, `INCLUDE_DIRECTORIES`
  and `TARGET_LINK_LIBRARIES` uses are unchanged). The `FIND_PACKAGE(GTK2)` fallback
  never worked against the sysroot and is now a `FATAL_ERROR` on missing pkg-config.
* `dialogues.cpp`: `GTK_STOCK_*` buttons -> `"_Cancel"` / `"_Open"` / `"_Save"`
  (stock items are deprecated in GTK 3); the extension list, which used to be parsed
  and then ignored on Linux, becomes a `GtkFileFilter` plus an "All Files" entry; the
  buffer-size check that was immediately overwritten by `err = NO_ERR` moves into
  `CopyResultPath()` so `USER_BUFFER_TOO_SMALL` can actually be returned.
* `linux_gtk.h`: comment only (`#include <gtk/gtk.h>` is the same header in GTK 3).

Dependencies: `libgtk-3-dev` (instead of `libgtk2.0-dev`) pulls in cairo, pango,
atk, gdk-pixbuf, epoxy, at-spi, fribidi, xkbcommon etc. — 314 packages / ~601 MiB
installed vs 228 / 347 for GTK 2. The sysroot debs must come from the **host's**
Debian release (trixie): unpacking bookworm's `libc6-dev` puts glibc 2.36 headers in
front of the host's glibc 2.41, which fails with `stdlib.h:730: expected initializer
before '__COLD'` under GCC 14.

Runtime: GTK 3 aborts with `No GSettings schemas are installed on the system` unless
compiled schemas are present. Fetch `gsettings-desktop-schemas` + `libglib2.0-bin` into
the sysroot and run

    LD_LIBRARY_PATH=<sysroot>/usr/lib/x86_64-linux-gnu \
      <sysroot>/usr/bin/glib-compile-schemas \
      --targetdir=<sysroot>/usr/share/glib-2.0/schemas \
      <sysroot>/usr/share/glib-2.0/schemas

then launch the engine with `GSETTINGS_SCHEMA_DIR=<sysroot>/usr/share/glib-2.0/schemas`.

Verified with the engine's own object file (not a stand-in): `dialogues.cpp.o` compiles
clean under `-Wall` against gtk+-3.0 3.24.49; `build/og/CMakeFiles/Overgrowth.dir/link.txt`
now carries `-lgtk-3 -lgdk-3 -lpangocairo-1.0 -lpango-1.0 -lharfbuzz -latk-1.0 -lcairo-gobject
-lcairo -lgdk_pixbuf-2.0 -lgio-2.0 -lgobject-2.0 -lglib-2.0` and no gtk2; a harness linked
against that object plus `libOvergrowthCompat.a` / `libOvergrowthLogging.a` called
`Dialog::readFile("xml", …)` and `Dialog::writeFile(…)` on Xvfb :77 — cancelling returned
`NO_SELECTION` and accepting returned `NO_ERR` with the chosen path
(`shots/gtk3_dialog.png`).

GTK 4 was considered and rejected on the same tree: `gtk_dialog_run()` and
`gtk_file_chooser_get_filename()` no longer exist there, `gtk_file_chooser_set_current_folder()`
takes a `GFile*`, `gtk_window_destroy()` replaces `gtk_widget_destroy()`, and the modern
replacement `GtkFileDialog` is async-only — which would force the 19 blocking `Dialog::`
call sites (9 inside ImGui draw code) into a state machine. An ImGui-based picker has the
same async problem plus a file-browser widget to write from scratch; it is the right move
only if GTK is to be dropped entirely.

**Merged:** `ouruin` fast-forwarded to `sdlop-port` at `3c22c8e7` (2026-12-21), so the
SDLop port, placeholder data, port notes and the GTK 3 switch are all on `ouruin`.
`main` still lacks `ouruin` (2 commits ahead: PR #159, an ARM crash-header fix); it can take
a trivial merge later.

## 10. Dead-dependency cleanup (2026-12-21)

Removed only what nothing in the Linux build references; every removal was re-checked
with a grep over `Projects/CMakeLists.txt` + `Source/` + `Tools/` first, and the affected
translation units were recompiled afterwards.

`git rm -r` (523 files):

| Path | Was |
|---|---|
| `Libraries/Linux/` (23 MB) | 2013 Steam-runtime prebuilts (`libalut`, `libopenal 1.16`, `libudev 0.13`, `libffmpegsumo`, `libsteam_api`, a `git` binary) plus `include/{AL,ogg,vorbis}` headers. Nothing linked it; only `include/AL` supplied `<al.h>`/`<alc.h>` |
| `Libraries/qhull_git_22feb2012/` (3.6 MB) | never referenced by CMake or Source |
| `Libraries/jsoncpp-0.y.z/` (1.5 MB) | redundant: `Source/JSON/jsoncpp.cpp` is the amalgamated copy and is what compiles |
| `Libraries/OpenAL 1.1 SDK/` (1.3 MB) | Creative's old AL header set, unreferenced |
| `Libraries/vtune/` | Intel VTune headers, unreferenced |
| `Projects/{qslim,libgfx,mixkit}/` | CMakeLists-only stubs pointing at `Libraries/qslim-2.1/`, which is not in the repo |
| `Projects/mock/`, `Projects/mock-rsync.txt` | EPEL-6 mock build-container scripts (still listing `gtk2`, `GConf2`, `dbus-glib`) |
| `Projects/cmake/FindSDL2.cmake`, `FindSDL2NET.cmake` | SDL2-era find modules, no longer used (SDLop is found directly) |

CMake fixes that go with it (`Projects/CMakeLists.txt`):

* `IF(LINUX)` include block: dropped `LinuxInclude` (a path that does not exist),
  `${LIBDIR}/Linux/include`, `${LIBDIR}/Linux/include/AL` and `${LIBDIR}/${FFTW_DIR}`
  (FFTW_DIR is never defined anywhere — it expanded to `${LIBDIR}/`), and added
  `${OPENAL_INCLUDE_DIR}/AL` so `Source/Wrappers/openal.h`'s bare `<al.h>`/`<alc.h>`
  resolve to the found OpenAL (the sysroot one on this box) now that the vendored copy
  is gone. `WIN32` block: same dead `${LIBDIR}/${FFTW_DIR}` removed.
* `LIB_ROOT` (used only by the optional `DO_DIST_ARCHIVE` bundle) now points at
  `${SYSROOT_DIR}/usr/lib/x86_64-linux-gnu`, falling back to the build dir, instead of
  the deleted `Libraries/Linux/lib64`.

Code cleanup:

* `Source/Sound/al_audio.cpp` — deleted the `/* … */`-commented `FFTConvolutionFilter`
  implementation (146 lines; it called FFTW, which is not in the tree and not linked) and
  the commented call-site block around `_convolution_filter`; the `LOGE` explaining the
  filter is unsupported stays. Matching commented declaration removed from `al_audio.h`.
* Unit tests are now opt-in: new option `ENABLE_UNIT_TESTS` (default `OFF`) guards both
  `ADD_DEFINITIONS(-DUNIT_TESTS)` and `target_add_grouped_source(Overgrowth UnitTests)`,
  replacing the old `# TODO: Make another target called "DeployRelease" that doesn't
  include UNIT_TESTS`. `-DENABLE_UNIT_TESTS=ON` restores the previous behaviour.
  (`tut-framework` stays in the tree and on the include path for that case.)

Verified after the change: `cmake` reconfigure is clean; `Source/Sound/*.cpp` (15 TUs),
`Source/Compat/{Linux,UNIX}/*.cpp`, `Source/Main/main.cpp`, `Source/Main/engine.cpp`,
`Source/Internal/dialogues.cpp`, `Source/Internal/filesystem.cpp` and
`Source/JSON/jsoncpp.cpp` all compile; `al.h`/`alc.h` now resolve from
`sysroot/usr/include/AL`; the build files no longer mention `UnitTests` and the
`-DUNIT_TESTS` define is gone from `flags.make`.

Left in place on purpose (Windows/macOS or opt-in only — say the word to drop them too):
`Libraries/openssl` (224 MB), `Libraries/breakpad` (40 MB), `Libraries/openal-soft-1.18.{0,2}-bin`
(58 MB), `Libraries/openvr-master` (29 MB), `Libraries/SDL2-2.0.20` + `SDL2_net-2.0.1`
(14 MB), `Libraries/protobuf`, `Libraries/GameNetworkingSockets-1.4.0`,
`Libraries/ovr_sdk_win_1.12.0_public`, `Libraries/NvToolsExt`, `Libraries/nvapi`,
`Libraries/msvc11redist`, `Libraries/{ogg,vorbis,zlib1.2.7,macogg,macvorbis}` — all reachable
only from `IF(WIN32)` / `IF(APPLE)` blocks, `ENABLE_STEAMWORKS`, `BREAKPAD`, or VR.
