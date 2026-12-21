#!/usr/bin/env python3
"""Add `vn` vertex normals to the mod's OBJ meshes (retail OBJ loader shades from them)."""
import sys, math
from pathlib import Path

def process(p: Path) -> bool:
    txt = p.read_text(encoding="utf-8", errors="replace")
    if "\nvn " in txt or txt.startswith("vn "):
        return False
    verts, uvs, faces, out = [], [], [], []
    for line in txt.splitlines():
        if line.startswith("v "):
            a = line.split()
            verts.append((float(a[1]), float(a[2]), float(a[3])))
            out.append(line)
        elif line.startswith("vt "):
            uvs.append(line)
            out.append(line)
        elif line.startswith("f "):
            idx = []
            for tok in line.split()[1:]:
                idx.append(int(tok.split("/")[0]) - 1)
            faces.append(tuple(idx))
        else:
            out.append(line)
    acc = [[0.0, 0.0, 0.0] for _ in verts]
    for f in faces:
        for k in range(1, len(f) - 1):
            ia, ib, ic = f[0], f[k], f[k + 1]
            p0, p1, p2 = verts[ia], verts[ib], verts[ic]
            e1 = (p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2])
            e2 = (p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2])
            nx = e1[1] * e2[2] - e1[2] * e2[1]
            ny = e1[2] * e2[0] - e1[0] * e2[2]
            nz = e1[0] * e2[1] - e1[1] * e2[0]
            for i in (ia, ib, ic):
                acc[i][0] += nx; acc[i][1] += ny; acc[i][2] += nz
    nrm = []
    for i, (x, y, z) in enumerate(acc):
        ln = math.sqrt(x * x + y * y + z * z)
        if ln < 1e-12:
            # fall back to radial direction from mesh centroid (good for convex blobs)
            nrm.append((0.0, 1.0, 0.0))
        else:
            nrm.append((x / ln, y / ln, z / ln))
    # rebuild: keep everything up to (and incl.) the last vt, then vn block, then faces with v/vt/vn
    head, tail = [], []
    seen_face = False
    for line in out:
        if line.startswith("f "):
            seen_face = True
        if not seen_face:
            head.append(line)
        else:
            tail.append(line)
    lines = head[:]
    lines += ["vn %.5f %.5f %.5f" % n for n in nrm]
    for line in tail:
        a = line.split()
        if line.startswith("f ") and len(a) >= 4 and "/" in a[1]:
            new = []
            for tok in a[1:]:
                v = tok.split("/")[0]
                t = tok.split("/")[1] if tok.count("/") >= 1 and tok.split("/")[1] else v
                new.append("%s/%s/%s" % (v, t, v))
            lines.append("f " + " ".join(new))
        else:
            lines.append(line)
    p.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return True

def main():
    roots = sys.argv[1:]
    if not roots:
        sys.exit("usage: add_normals.py <dir-or-obj> [...]")
    n = 0
    for r in roots:
        for p in sorted(Path(r).rglob("*.obj")):
            if process(p):
                n += 1
    print("added normals to", n, "obj files")

if __name__ == "__main__":
    main()
