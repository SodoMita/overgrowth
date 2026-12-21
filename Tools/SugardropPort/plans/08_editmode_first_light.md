# 2026-12-20 — Engine boots into stock Edit Mode on a level

## What works now
- `out/og/Overgrowth.bin.x86_64` starts under Xvfb :77 (Mesa llvmpipe, GL 4.5 core), creates the
  window, compiles the full stock GLSL shader set (Data/GLSL, 146 files), builds framebuffers,
  loads a level XML from the mod, spawns its EnvObjects and enters **stock Edit Mode**:
  the real Overgrowth menu bar (File / Edit / View / Selected / Load / Settings / Nav Mesh /
  Dialogue / Windows / Debug / Help) is drawn by the stock UI.
- Screenshot: `shots/editmode_meadow_first_light.png` (800x600 window on 1280x720 Xvfb root).

## What was needed to get here (in order, all placeholder data — no retail files)
1. `Data/Sounds/voice/phonemes.txt` (empty placeholder)
2. `Data/Animations/retarget.xml` (placeholder retarget schema)
3. sRGB GLX fallback in `Source/Graphics/graphics.cpp` (Xvfb advertises 0 sRGB FBConfigs)
4. `Data/Textures/noise.tga` + 4 cursor PNGs (`placeholder_gen/make_data.py`)
5. `Data/Fonts/{Inconsolata.otf,Lato-Regular.ttf,OpenSans-Regular.ttf}` — copies of the sysroot
   DejaVu fonts (permits-free) under the names the engine asks for
6. ~70 more `Data/...` placeholders: every literal `Data/...` path in Source
   (cursors, terrain defaults, eyeflare/blood/decal textures, sky images, engine OBJs,
   25 silent WAVs, `Data/Images/full_fallback.png`) — `make_data.py` now emits all of them
7. `Data/Materials/{base,default}.xml` — placeholder material XML. Without them `Material::Load`
   segfaults on a NULL `FirstChild("events")`. NOTE: leave `soundgroup` empty; a non-empty
   soundgroup makes `Material::ReturnPaths` crash (SoundGroupInfo lookups)
8. Level: the mod's own `sugardrop_meadow.xml` still crashes the engine because its descriptor
   XMLs were authored for the `video/runtime` stand-in, not the retail engine:
   - `mod.xml` has no `<Id>` -> `kValidityIDMissing` (mod is skipped)
   - `Data/Objects/Hotspots/*.xml` lack `<BillboardColorMap>`
   - `Data/Characters/*.xml` are one-file KayKit converters (bones+vertices+animations inline),
     but the engine wants `ActorFile` (`<Actor><Character>..</Character><ControlScript>..`)
     pointing at a `Character` file with `<appearance obj_path= skeleton=>`, plus binary
     `.bone` skeleton + skinned OBJ, and the engine `Character::Load` segfaults on our format
   - `Data/Materials/` had no XML at all
   So `mod/Data/Levels/sugardrop_meadow_engine.xml` = the same level with `<Hotspots>` and
   `<ActorObjects>` stripped: EnvObjects-only. That loads and runs indefinitely (no crash).

## Known rough edges (next)
- Scene is heavily overexposed / washed out: placeholder flat-color textures, sky dome
  placeholder, no lightmaps. Cosmetic; needs a settings/exposure pass or better placeholders.
- Audio: OpenAL buffer creation fails (`al_audio_buffer.cpp: 34` AL_INVALID_NAME) — sounds are
  queued before the sound system is up; non-fatal.
- `Data/LevelInfo/<level>_linfo.xml` missing -> `levelxmlparser.cpp: 75` error (non-fatal).
- Navmesh files missing (non-fatal warnings).
- Actors/hotspots/scripts not yet loadable in-engine: needs the real descriptor formats above.
