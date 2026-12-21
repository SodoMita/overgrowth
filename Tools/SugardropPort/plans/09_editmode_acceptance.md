# 09 — Edit Mode acceptance: stock editor working on placeholder data

Continues `08_editmode_first_light.md`. Everything below is the *stock* Overgrowth
editor (`og/Source/Editors/map_editor.cpp`, `og/Source/GUI/dimgui/dimgui.cpp`) running on
our placeholder Sugardrop mod; no retail data was fetched or used.

## Status table

| Capability | Status | Evidence |
|---|---|---|
| Level loads in the engine | PASS | `shots/accept_0_loaded.png` |
| Free editor camera (WASD / drag) | PASS | earlier runs 26–29 |
| Select all / deselect all (`ctrl+a`, `q`) | PASS | `shots/accept_1_selected.png` |
| Translate drag (`t` held) persists to XML | **PASS** | run 32: 34/34 objects `t0 += 5.18183` in saved level |
| Rotate drag (`r` held) persists to XML | **PASS** | run 32: 34/34 `q1 = 0.00138245` |
| Scale drag (`e` held) persists to XML | **PASS** | run 32: 34/34 `s0 = s1 = s2 = 3.88892` |
| Spawner lists our props | **PASS** | run 32: typing `candy` lists Candy Turf / Candy Pine / Candy Cane / Candy Gate |
| Spawn a prop from the spawner and place it | **PASS** | run 32: Candy Cane spawned, clicked into the level, present as a new `EnvObject` in the saved XML |
| ImGui text input (spawner search) | **PASS** | run 31/32: typed text appears in the search box |
| Save level XML (`ctrl+s`) | **PASS** | `r32_spawn` written; subsequent `ctrl+s` saves in place with backup |
| Sky editor | not yet exercised | sun/colour widgets exist in the Scenegraph window |
| Legible / coloured rendering | outstanding | flat grey sky, props still blown-out white |
| Actors / hotspots in Edit Mode | outstanding | `Character::Load` crash with our skeleton; hotspot file exists but not spawned yet |

## Fixes that unblocked Edit Mode

### 1. `SDL_StartTextInput` — ImGui text fields were dead
SDLop only emits `SDL_TEXTINPUT` while text input is active on the window
(`sdlop/src/SDL_keyboard.c:1099`). The SDL2-era engine never called `SDL_StartTextInput`.
Patch in `og/Source/Graphics/graphics.cpp` right after `LOGI << "Created window"`:

```cpp
SDL_StartTextInput(sdl_window_);
```

Verified: `ctrl+l` spawner search accepts typed text.

### 2. The mod has to be *active* for the spawner to see it
`ParseSpawner()` (`dimgui.cpp:1774`) walks `ModLoading::Instance().GetMods()` and skips
inactive mods. Local-folder mods default to **inactive**
(`modloading.cpp:1385` — `ModSourceLocalModFolder → Activate(false)`), and the flag is
read from `~/.local/share/Overgrowth/modconfig.xml` (written as an empty
`<ActiveMods />` on first run). Engine activation state now:

```xml
<?xml version="2.0" ?>
<ActiveMods>
    <ModInstance id="sugardrop-saga" activated="true" modsource="local" version="1.0.0"/>
</ActiveMods>
```

(Backup of the pristine file: `/tmp/modconfig.bak.xml`.)

### 3. `mod.xml` needs `<Item>` entries — that is the whole spawner catalogue
`modloading.cpp:1135-1178` parses `<Item title="…" category="…" path="…" thumbnail="…"/>`
(each becomes a `ModInstance::Item`). Our mod had none, which is why the popup stayed
empty even after the mod was activated. `sugardrop-saga/modgen/build.py:write_mod_xml()`
now emits one `<Item>` per prop in `PROPS` (27 entries, category `Sugardrop Props`,
`path="Data/Objects/<name>.xml"`, `thumbnail="Data/Textures/Props/<name>.png"`).
Mod rebuild recipe unchanged (keep the level XML across rebuild).

### 4. Drags need slow, stepped mouse motion under llvmpipe
`UpdateTransformTool` → `DetermineToolMode` → `GetMouseTransformation`
(`map_editor.cpp:2975`, `3433`, `3483`). Under llvmpipe the frame time is long enough
that a drag whose press/move/release all land inside one frame starts and ends with the
same `mouseray`, so `GetTranslation()` / `GetScale()` return the identity transform
(zero delta) and `GetRotation()` returns a near-identity quaternion. Symptoms: history
states still get saved (start/end are seen) and `Unhandled mode: TRANSLATE_CAMERA_PLANE`
is logged (that warning is benign — it is the left-button-drag mode, handled in
`DetermineToolMode`, just not in the preview `switch` in `StartMouseTransformation`).

Rules that make drags stick:

* Hold `t` / `r` / `e` down for the whole drag (`xdotool keydown` … `keyup`); tapping the
  key does nothing (`KeyCommand::CheckDown` is polled during the drag).
* Move in steps of ~20–25 px with ~1.1 s between steps (≈1 step per frame at llvmpipe
  speed).
* Selection: `ctrl+a` (after one click in the viewport) or a double-click (< 300 ms,
  `Mouse::MouseDownEvent`). A single click does **not** select an object.
* `ctrl+s`: the first save of a loaded level opens the GTK `Save File` dialog (wait for
  the window in a retry loop; `xdotool windowfocus` on the dialog, type the name
  verbatim with no `.xml`, press Return). Every later `ctrl+s` saves **in place** and
  moves the previous file to `Data/backup/<name>N` — handy for before/after diffs.

## Verified numbers (run 32, `/home/user/.local/share/Overgrowth/Data/r32_spawn`)

Baseline after spawn+save: 34 objects (33 source + spawned Candy Cane at
`(-2.60601, 4.21305, -8.68671)`).

* translate (`t` held, six 25 px steps): all 34 objects `t0` shifted `+5.18183`
  (Candy Cane `-2.60601 → 2.57582`, ground `0 → 5.18183`, island `24 → 29.1818`).
* rotate (`r` held, stepped): all 34 `q1 = 0.00138245`, `q3 = 0.999999`
  (euler_y ≈ 0.0027649 rad).
* scale (`e` held, stepped): all 34 `s0=s1=s2 = 3.88892`.
* saved-file format is the engine's own: `<Type>saved</Type>`, per-object
  `t0..t2 / s0..s2 / q0..q3 / euler_x..z / id / color_* / overbright / type_file`.

## Changed files

* `og/Source/Graphics/graphics.cpp` — `SDL_StartTextInput(sdl_window_)`.
* `/home/user/sugardrop-saga/modgen/build.py` — `write_mod_xml()` emits `<Item>` entries.
* `/home/user/sugardrop-saga/mod/mod.xml` — rebuilt with 27 `<Item>` entries.
* `/home/user/.local/share/Overgrowth/modconfig.xml` — activates `sugardrop-saga`.
* `tools/editor_drive.sh` — rewritten with the working macro (slow stepped drags, held
  modifier keys, save-dialog retry loop, transform-count report).

## Next

1. Spawner-recent list + spawn a hotspot (our `Data/Objects/Hotspots/*.xml`) and confirm
   it lands in `<Hotspots>` in the saved XML.
2. Sky editor: drag sun position / colour in the Scenegraph window and confirm the
   `<Sky>` block changes on save.
3. Rendering: 96×96 NPOT `*_n.png` → 128², coloured sky (`sky_meadow.png` / `sky.cpp`
   bake), `ShaderName cubemap` → stock lit shader, so props are legible rather than
   blown-out white.
4. Actors: fix the `Character::Load` crash on our skeleton so actors can be placed and
   transformed in Edit Mode.

---

## Follow-up (2026-12-21)

All three open items from the "next" list above were worked on; see `plans/10_video_and_new_level.md`.

- **Sky / legible rendering:** the uniform grey was *not* exposure. Placeholder `skyland.obj` was a box
  enclosing the camera and was painted flat 0.5 grey into the sky cubemap (tone-maps to exactly
  160,160,160); `horizonband` was opaque (alpha 255) and also a box; `skydome.obj` was a box. Fixed in
  `placeholder_gen/make_data.py` (hemisphere dome, thin quads, alpha-gradient horizon band). Sky now
  renders as a proper blue gradient with clouds and stars. `HDR White point` raised 0.9 → 1.6.
- **NPOT:** `gumdrop_rock` textures 96 → 128 (`modgen/assets.py`).
- **New level:** `sugardrop_courtyard_engine.xml` (Sugarplum Courtyard) — 44 EnvObjects, loads cleanly,
  listed in `mod.xml`, own script and sky dome.
- **Video:** `tools/editor_video.sh` → `shots/editmode_courtyard_demo.mp4` (51.2 s, 1280×720, h264),
  contact sheet `shots/editmode_demo_contact_sheet.png`. Saved level
  `~/.local/share/Overgrowth/Data/sugardrop_courtyard_edit`: 44 objects, 44 rotated.
- **Still open:** prop ColorMaps are not reaching the shader — meshes sample the blank
  `diffuse.tga` (proven by tinting it red). Likely the `envobject #DETAIL_OBJECT` tex-uniform binding
  (log: `tex uniform N is set to 1617 … outside the normal range`). Details in plan 10 §4.
