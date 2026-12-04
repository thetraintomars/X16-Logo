#!/usr/bin/env python3
"""make_logo.py — generate the X16 Logo turtle emblem.

A top-down turtle, head up, painted in the horizontal rainbow bands of the
Commander X16 boot "butterfly". Scutes on the shell are separated by
transparent gaps (palette index 0), so the logo works as a VERA sprite or
over any background.

Outputs (in assets/logo/):
  turtle-<N>.png      native-size pixel art with transparency
  turtle-<N>-x8.png   nearest-neighbour enlargement (README / preview)
  TURTLE<N>.BIN       raw 8 bpp VERA data (row-major, index 0 = transparent)

Usage: python3 tools/make_logo.py [size ...]      (default: 64)
Requires Pillow.
"""
import math
import os
import sys

from PIL import Image

# X16 boot-logo rainbow, top to bottom, as VERA default palette indices.
BANDS = [4, 14, 3, 5, 7, 8, 2]   # purple, light blue, cyan, green, yellow, orange, red

# VERA default palette (first 16 entries), for PNG output.
PAL16 = [
    (0x00, 0x00, 0x00), (0xFF, 0xFF, 0xFF), (0x88, 0x00, 0x00), (0xAA, 0xFF, 0xEE),
    (0xCC, 0x44, 0xCC), (0x00, 0xCC, 0x55), (0x00, 0x00, 0xAA), (0xEE, 0xEE, 0x77),
    (0xDD, 0x88, 0x55), (0x66, 0x44, 0x00), (0xFF, 0x77, 0x77), (0x33, 0x33, 0x33),
    (0x77, 0x77, 0x77), (0xAA, 0xFF, 0x66), (0x00, 0x88, 0xFF), (0xBB, 0xBB, 0xBB),
]

# ---- geometry in normalised units: x, y in [0, 1], y down ----------------

SHELL_C = (0.5, 0.53)
SHELL_R = (0.27, 0.33)          # outer shell radii
INNER = 0.72                    # marginal-scute ring: inner ellipse scale
HEAD_C, HEAD_R = (0.5, 0.115), (0.075, 0.095)
TAIL = [(0.45, 0.84), (0.55, 0.84), (0.5, 0.96)]

# (centre, radii, angle in degrees) for flippers; angle rotates the ellipse
FLIPPERS = [
    ((0.21, 0.30), (0.17, 0.065), -35),   # front left, sweeping up/out
    ((0.79, 0.30), (0.17, 0.065), 35),    # front right
    ((0.28, 0.82), (0.12, 0.06), 40),     # rear left, sweeping down/out
    ((0.72, 0.82), (0.12, 0.06), -40),    # rear right
]

# Voronoi seeds for the central scutes: vertebrals down the midline,
# costals either side (as on a real carapace).
SEEDS = [
    (0.50, 0.33), (0.50, 0.53), (0.50, 0.73),          # vertebral
    (0.34, 0.38), (0.66, 0.38),                         # costal pair 1
    (0.32, 0.56), (0.68, 0.56),                         # costal pair 2
    (0.36, 0.72), (0.64, 0.72),                         # costal pair 3
]
VERT_STRETCH = 1.6   # makes vertebral scutes wider (hexagon-ish) than tall
MARGINALS = 18       # number of marginal scutes around the rim


def in_ellipse(x, y, c, r, angle=0.0, scale=1.0):
    dx, dy = x - c[0], y - c[1]
    if angle:
        a = math.radians(angle)
        dx, dy = dx * math.cos(a) + dy * math.sin(a), -dx * math.sin(a) + dy * math.cos(a)
    return (dx / (r[0] * scale)) ** 2 + (dy / (r[1] * scale)) ** 2 <= 1.0


def in_triangle(x, y, tri):
    (x1, y1), (x2, y2), (x3, y3) = tri
    d = (y2 - y3) * (x1 - x3) + (x3 - x2) * (y1 - y3)
    a = ((y2 - y3) * (x - x3) + (x3 - x2) * (y - y3)) / d
    b = ((y3 - y1) * (x - x3) + (x1 - x3) * (y - y3)) / d
    return a >= 0 and b >= 0 and 1 - a - b >= 0


def region(x, y):
    """Return a region id for the point, or None for empty space.

    Different ids that touch get a transparent gap drawn between them."""
    if in_ellipse(x, y, SHELL_C, SHELL_R):
        if not in_ellipse(x, y, SHELL_C, SHELL_R, scale=INNER):
            # marginal ring, split into wedges
            ang = math.atan2((y - SHELL_C[1]) / SHELL_R[1], (x - SHELL_C[0]) / SHELL_R[0])
            # offset so a seam falls on the midline at head and tail
            k = int(((ang + math.pi / 2) % (2 * math.pi)) / (2 * math.pi) * MARGINALS)
            return ("marg", k)
        best, bi = 1e9, 0
        for i, (sx, sy) in enumerate(SEEDS):
            w = VERT_STRETCH if i < 3 else 1.0
            d = ((x - sx) / w) ** 2 + (y - sy) ** 2
            if d < best:
                best, bi = d, i
        return ("scute", bi)
    if in_ellipse(x, y, HEAD_C, HEAD_R):
        return ("head", 0)
    for i, (c, r, a) in enumerate(FLIPPERS):
        if in_ellipse(x, y, c, r, a):
            return ("flip", i)
    if in_triangle(x, y, TAIL):
        return ("tail", 0)
    return None


def render(n):
    ids = [[region((i + 0.5) / n, (j + 0.5) / n) for i in range(n)] for j in range(n)]
    out = [[0] * n for _ in range(n)]
    rows = [y for y in range(n) if any(ids[y])]
    top, height = rows[0], rows[-1] - rows[0] + 1
    for y in range(n):
        for x in range(n):
            r = ids[y][x]
            if r is None:
                continue
            # 1-px gap: transparent if the right or lower neighbour belongs
            # to a different (non-empty) region.
            gap = False
            for dx, dy in ((1, 0), (0, 1)):
                xx, yy = x + dx, y + dy
                if xx < n and yy < n and ids[yy][xx] is not None and ids[yy][xx] != r:
                    gap = True
            if gap:
                continue
            band = min(len(BANDS) - 1, (y - top) * len(BANDS) // height)
            out[y][x] = BANDS[band]
    return out


def save(n, pix, outdir):
    img = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    for y in range(n):
        for x in range(n):
            c = pix[y][x]
            if c:
                img.putpixel((x, y), PAL16[c] + (255,))
    img.save(os.path.join(outdir, f"turtle-{n}.png"))
    big = img.resize((n * 8, n * 8), Image.NEAREST)
    big.save(os.path.join(outdir, f"turtle-{n}-x8.png"))
    bg = Image.new("RGBA", big.size, (0, 0, 0, 255))
    bg.alpha_composite(big)
    bg.convert("RGB").save(os.path.join(outdir, f"turtle-{n}-preview.png"))
    with open(os.path.join(outdir, f"TURTLE{n}.BIN"), "wb") as f:
        f.write(bytes(c for row in pix for c in row))


def main():
    sizes = [int(s) for s in sys.argv[1:]] or [64]
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    outdir = os.path.join(root, "assets", "logo")
    os.makedirs(outdir, exist_ok=True)
    for n in sizes:
        save(n, render(n), outdir)
        print(f"wrote assets/logo/turtle-{n}.png, turtle-{n}-x8.png, TURTLE{n}.BIN")


if __name__ == "__main__":
    main()
