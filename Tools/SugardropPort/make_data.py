#!/usr/bin/env python3
"""Generate placeholder engine data (no retail assets) needed for the stock
Overgrowth engine to boot and reach Edit Mode with the Sugardrop Saga mod.

Everything here is procedurally drawn with PIL -- flat colours and simple
shapes, no external art. Writes into <engine Data dir> so FindFilePath() finds
it there (the engine resolves Data/... against kDataPaths).
"""
import os
import sys
import math
from PIL import Image, ImageDraw

OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
    os.path.dirname(os.path.abspath(__file__)), "..", "engine_placeholder_data", "Data")
OUT = os.path.abspath(OUT)


def ensure(*parts):
    p = os.path.join(OUT, *parts)
    os.makedirs(p, exist_ok=True)
    return p


def save(img, *parts):
    head, tail = os.path.split(os.path.join(*parts))
    d = ensure(head) if head else ensure()
    path = os.path.join(d, tail)
    img.save(path)
    print("wrote", path, img.size, img.mode)


def solid(w, h, color, mode="RGBA"):
    return Image.new(mode, (w, h), color)


def cursor_asset(name, color=(255, 255, 255, 255), edge=(0, 0, 0, 255)):
    """32x32 arrow cursor in the same layout the engine expects (offset 12,15)."""
    img = solid(32, 32, (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    # classic pointer triangle
    pts = [(12, 15), (12, 29), (16, 25), (19, 29), (21, 28), (18, 24), (23, 24)]
    d.polygon(pts, fill=color, outline=edge)
    save(img, "Textures", "Cursors", name)


def noise_texture(name, size=256, seed=7):
    """Tileable-ish greyscale noise, used by the engine's shaders."""
    import random
    rnd = random.Random(seed)
    img = Image.new("L", (size, size))
    px = img.load()
    for y in range(size):
        for x in range(size):
            px[x, y] = rnd.randrange(0, 256)
    save(img.convert("RGB"), "Textures", name)


def flat_texture(name, size=256, color=(128, 128, 128)):
    img = solid(size, size, color + (255,))
    save(img, "Textures", name)


def checker(name, size=256, a=(200, 200, 200), b=(140, 140, 140), cells=16):
    img = Image.new("RGB", (size, size))
    d = ImageDraw.Draw(img)
    step = size // cells
    for y in range(cells):
        for x in range(cells):
            c = a if (x + y) % 2 == 0 else b
            d.rectangle([x * step, y * step, (x + 1) * step - 1, (y + 1) * step - 1], fill=c)
    save(img, "Textures", name)


def _extra():
    """Second batch: every Data/ file the engine source references by literal path."""
    # --- more cursors ---
    for n in ("link_nocompress.png", "minus_nocompress.png", "plus_nocompress.png",
              "pointer_nocompress.png", "rotate_circle_nocompress.png",
              "unlink_nocompress.png"):
        cursor_asset(n)

    # --- terrain defaults ---
    flat_texture(os.path.join("Terrain", "default_c.png"), 256, (110, 150, 90))
    flat_texture(os.path.join("Terrain", "default_d.png"), 256, (128, 128, 255))
    flat_texture(os.path.join("Terrain", "default_hm.png"), 256, (128, 128, 128))  # heightmap mid-grey
    flat_texture(os.path.join("Terrain", "default_w.png"), 256, (0, 0, 0))
    flat_texture(os.path.join("Terrain", "scrubby_hills", "scrubby_hills_grass.png"), 256, (120, 160, 100))

    # --- misc textures ---
    flat_texture("bloodsplat_c.tga", 64, (150, 20, 20))
    flat_texture("diffuse.tga", 64, (200, 200, 200))
    flat_texture("diffusebump.tga", 64, (128, 128, 255))
    flat_texture("error.tga", 64, (255, 0, 255))
    flat_texture("eyeflarecolor_nocompress.tga", 32, (255, 220, 150))
    flat_texture("eyeflarematte.tga", 32, (255, 255, 255))
    flat_texture("eyeflarestreaks_nocompress.tga", 64, (255, 230, 180))
    flat_texture("eyeflarestreaksblur1_nocompress.tga", 64, (255, 230, 180))
    flat_texture("eyeflarestreaksblur2_nocompress.tga", 64, (255, 230, 180))
    flat_texture("fur_fin.tga", 32, (140, 110, 80))
    flat_texture("logo.tga", 256, (60, 120, 90))
    noise_texture("purenoise_nocompress.tga", 256, seed=11)
    # Horizon fog band: fog.frag reads ONLY tex0.a as the blend mask against the
    # sky cubemap (out_color = vec4(cubemap, tex0.a)). An opaque (alpha=255) band
    # painted a flat grey box over the entire sky, which is what made the sky
    # render as uniform (160,160,160). Make it a soft band: opaque at the
    # horizon line, transparent at the top and bottom.
    def horizonband(name, w=256, h=256):
        img = Image.new("RGBA", (w, h), (200, 220, 255, 0))
        px = img.load()
        for y in range(h):
            t = y / (h - 1)
            # band centred at t=0.5 (horizon), fades to 0 at t=0.1 and t=0.9
            a = max(0.0, 1.0 - abs(t - 0.5) / 0.40)
            a = a * a * (3 - 2 * a)          # smoothstep
            av = int(round(a * 220))
            for x in range(w):
                px[x, y] = (200, 220, 255, av)
        save(img, "Textures", *name.split(os.sep))
    horizonband(os.path.join("skies", "horizonband_nocompress.tga"))
    flat_texture("smoke.tga", 64, (180, 180, 180))
    flat_texture("spatterdecal.tga", 64, (160, 25, 25))
    flat_texture("stabdecal.tga", 64, (120, 20, 20))
    flat_texture(os.path.join("ui", "ogicon_casual.png"), 64, (120, 180, 120))
    flat_texture(os.path.join("ui", "ogicon_expert.png"), 64, (180, 140, 90))
    flat_texture(os.path.join("ui", "ogicon_hardcore.png"), 64, (180, 90, 90))
    flat_texture("whiteblock.tga", 8, (255, 255, 255))
    flat_texture("weight_perturb.tga", 64, (128, 128, 128))
    flat_texture(os.path.join("UI", "spawner", "thumbs", "Hotspot", "empty.png"), 64, (90, 90, 90))
    flat_texture(os.path.join("UI", "spawner", "thumbs", "Utility", "placeholder_arena_battle.png"), 64, (90, 110, 140))
    flat_texture(os.path.join("UI", "spawner", "thumbs", "Utility", "placeholder_arena_spawn.png"), 64, (110, 140, 90))
    checker(os.path.join("Images", "full_fallback.png"))

    # --- simple OBJ models (engine helpers) ---
    def obj_box(name, sx=1.0, sy=1.0, sz=1.0):
        v = [(-sx, -sy, -sz), (sx, -sy, -sz), (sx, sy, -sz), (-sx, sy, -sz),
             (-sx, -sy, sz), (sx, -sy, sz), (sx, sy, sz), (-sx, sy, sz)]
        f = [(1, 2, 3), (1, 3, 4), (5, 6, 7), (5, 7, 8), (1, 2, 6), (1, 6, 5),
             (2, 3, 7), (2, 7, 6), (3, 4, 8), (3, 8, 7), (4, 1, 5), (4, 5, 8)]
        lines = ["# placeholder OBJ (Sugardrop Saga placeholder_gen)", "o " + os.path.basename(name).replace(".obj", "")]
        for x, y, z in v:
            lines.append("v %.4f %.4f %.4f" % (x, y, z))
        for x, y, z in v:
            lines.append("vt %.4f %.4f" % ((x + 1) / 2, (y + 1) / 2))
        for a, b, c in f:
            lines.append("f %d/%d %d/%d %d/%d" % (a, a, b, b, c, c))
        d = ensure(*name.split(os.sep)[:-1])
        with open(os.path.join(d, os.path.basename(name)), "w") as fh:
            fh.write("\n".join(lines) + "\n")
        print("wrote", os.path.join(OUT, name))

    obj_box(os.path.join("Models", "engine", "light_point.obj"), 0.1, 0.1, 0.1)
    obj_box(os.path.join("Models", "engine", "lightprobe.obj"), 0.1, 0.1, 0.1)
    # --- sky helper models -------------------------------------------------
    # The sky bake (Source/Graphics/sky.cpp RenderCubeMap) draws, into each
    # cubemap face, a 90-degree perspective with near=0.01/far=100 from the
    # origin:
    #   pass 1 (DRAW_LAND):      sky_dome_model  (skydome.obj, textured with the
    #                            level's DomeTexture, must be INSIDE r=100)
    #   pass 2 (DRAW_LAND|DRAW_HORIZON): sky_land_model drawn with flat grey
    #                            colour 0.5 (or land texture), then
    #                            horizon_model with fog.frag.
    # A solid box for skyland/horizonband *encloses the camera* and fills every
    # face with flat grey 0.5 -> tone-mapped exact (160,160,160) = our old
    # "flat grey sky". They must be thin slabs only around/below the horizon.
    def obj_quad(name, corners, uvs, flip=False):
        """Two-triangle quad from 4 corners (CCW) + their UVs."""
        lines = ["# placeholder OBJ (Sugardrop Saga placeholder_gen)",
                 "o " + os.path.basename(name).replace(".obj", "")]
        for x, y, z in corners:
            lines.append("v %.4f %.4f %.4f" % (x, y, z))
        for u, v in uvs:
            lines.append("vt %.6f %.6f" % (u, v))
        if flip:
            lines += ["f 1/1 3/3 2/2", "f 1/1 4/4 3/3"]
        else:
            lines += ["f 1/1 2/2 3/3", "f 1/1 3/3 4/4"]
        d = ensure(*name.split(os.sep)[:-1])
        with open(os.path.join(d, os.path.basename(name)), "w") as fh:
            fh.write("\n".join(lines) + "\n")
        print("wrote", os.path.join(OUT, name))

    # skyland: a flat disc/quad at y=-0.5 (below the horizon, radius 90) that the
    # bake paints with flat grey 0.5 as distant ground. Only the downward-facing
    # cubemap faces see it; the dome above stays intact.
    obj_quad(os.path.join("Models", "skyland.obj"),
             [(-90.0, -0.5, -90.0), (90.0, -0.5, -90.0), (90.0, -0.5, 90.0), (-90.0, -0.5, 90.0)],
             [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)], flip=True)

    # horizonband: a thin quad band a bit below skyland's plane at r=92 so the
    # fog.frag alpha mask (soft band, transparent outside) blends the horizon.
    obj_quad(os.path.join("Models", "horizonband.obj"),
             [(-92.0, -0.35, -92.0), (92.0, -0.35, -92.0), (92.0, -0.35, 92.0), (-92.0, -0.35, 92.0)],
             [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)], flip=True)

    # skybox: 6-face unit cube in [-95,95] used only by Sky::Draw for the visible
    # sky (it samples the cubemap, geometry is just a back-facing container).
    obj_box(os.path.join("Models", "skybox.obj"), 95, 95, 95)

    # skydome: UV-sphere hemisphere r=95 (was a box). u wraps 0..1 around Y,
    # v goes 0 (nadir, -25) .. 1 (zenith, +95) matching the equirectangular
    # DomeTexture (sky_meadow.png: 1024x512, zenith at top).
    def obj_hemisphere(name, radius=95.0, rings=24, segs=48, y_min=-25.0):
        lines = ["# placeholder OBJ (Sugardrop Saga placeholder_gen)",
                 "o " + os.path.basename(name).replace(".obj", ""), "s 1"]
        vs, vts = [], []
        for r in range(rings + 1):
            tv = r / rings
            y = y_min + (radius - y_min) * tv       # -25 .. 95
            rr = math.sqrt(max(0.0, radius * radius - y * y))
            phi = math.acos(max(-1.0, min(1.0, y / radius)))  # 0 at zenith
            for s in range(segs + 1):
                u = s / segs
                th = u * 2.0 * math.pi
                vs.append((rr * math.cos(th), y, rr * math.sin(th)))
                vts.append((u, 1.0 - phi / math.pi))   # v=1 at zenith
        for x, y, z in vs:
            lines.append("v %.4f %.4f %.4f" % (x, y, z))
        for u, v in vts:
            lines.append("vt %.6f %.6f" % (u, v))
        idx = lambda r, s: r * (segs + 1) + s + 1
        for r in range(rings):
            for s in range(segs):
                a, b = idx(r, s), idx(r, s + 1)
                c, d = idx(r + 1, s + 1), idx(r + 1, s)
                lines.append("f %d/%d %d/%d %d/%d" % (a, a, c, c, b, b))
                lines.append("f %d/%d %d/%d %d/%d" % (a, a, d, d, c, c))
        d = ensure(*name.split(os.sep)[:-1])
        with open(os.path.join(d, os.path.basename(name)), "w") as fh:
            fh.write("\n".join(lines) + "\n")
        print("wrote", os.path.join(OUT, name), len(vs), "verts")
    obj_hemisphere(os.path.join("Models", "skydome.obj"))
    obj_box(os.path.join("Temp", "terrainlow.obj"), 10, 0.1, 10)

    # --- silent WAVs (the engine only plays them; content irrelevant) ---
    import wave, struct
    def wav(name, seconds=0.05, rate=22050, channels=1):
        d = ensure(*name.split(os.sep)[:-1])
        path = os.path.join(d, os.path.basename(name))
        with wave.open(path, "w") as w:
            w.setnchannels(channels); w.setsampwidth(2); w.setframerate(rate)
            w.writeframes(b"\x00\x00" * int(seconds * rate) * channels)
        print("wrote", path)
    wav(os.path.join("Sounds", "fall_whoosh.wav"))
    wav(os.path.join("Sounds", "filters", "dist_lowpass.wav"))
    wav(os.path.join("Sounds", "windmono.wav"), 0.2)


if __name__ == "__main__":
    print("OUT =", OUT)
    # --- cursors (Cursor.cpp) ---
    cursor_asset("cursor_nocompress.png")
    cursor_asset("translate_nocompress.png", color=(200, 230, 255, 255))
    cursor_asset("scale_nocompress.png", color=(200, 255, 200, 255))
    cursor_asset("rotate_nocompress.png", color=(255, 230, 200, 255))
    # --- core textures referenced by Graphics::InitScreen / shaders ---
    noise_texture("noise.tga")
    flat_texture("white.png", 8, (255, 255, 255))
    flat_texture("black.png", 8, (0, 0, 0))
    flat_texture("grey.png", 8, (128, 128, 128))
    flat_texture("flat_normal.png", 64, (128, 128, 255))
    _extra()

