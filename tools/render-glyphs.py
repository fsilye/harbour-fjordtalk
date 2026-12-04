#!/usr/bin/env python3
# Copyright (c) 2026 Frank Paul Silye
# SPDX-License-Identifier: Apache-2.0
"""Render FjordTalk's own line icons (server, team) in the Sailfish OS style.

Each icon is described once on a 64x64 grid like the system's icon-m-*
icons: rounded outlines about 4 units thick. The script writes a white PNG
(qml/images/icon-<name>.png, 256 px, tinted in QML by LineIcon) and the
matching SVG (icons/glyphs/icon-<name>.svg). Only Pillow is required.

Usage: python3 tools/render-glyphs.py   (run from the repository root)
"""

import math
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
PNG_SIZE = 256
SUPERSAMPLE = 4

# ("rrect", x0, y0, x1, y1, radius, stroke)  rounded rectangle outline
# ("line", x0, y0, x1, y1, stroke)           round caps
# ("dot", cx, cy, r)                         filled circle
# ("ring", cx, cy, r, stroke)                circle outline
# ("arc", cx, cy, r, start, end, stroke)     degrees, 0 = 3 o'clock, clockwise
GLYPHS = {
    # Two stacked server units, each with a status light and a slot.
    "server": [
        ("rrect", 8, 10, 56, 28, 6, 4), ("dot", 18, 19, 3.5), ("line", 30, 19, 46, 19, 4),
        ("rrect", 8, 36, 56, 54, 6, 4), ("dot", 18, 45, 3.5), ("line", 30, 45, 46, 45, 4),
    ],
    # Three people: the one in front larger, two behind.
    "team": [
        ("ring", 32, 22, 8, 4), ("arc", 32, 54, 16, 180, 360, 4),
        ("ring", 14, 28, 5.5, 3.5), ("arc", 14, 53, 11, 195, 290, 3.5),
        ("ring", 50, 28, 5.5, 3.5), ("arc", 50, 53, 11, 250, 345, 3.5),
    ],
}

STROKE = 'fill="none" stroke="#fff" stroke-linecap="round" stroke-linejoin="round"'


def arc_point(cx, cy, r, degrees):
    return cx + r * math.cos(math.radians(degrees)), cy + r * math.sin(math.radians(degrees))


def svg_shape(shape):
    kind, *v = shape
    if kind == "rrect":
        x0, y0, x1, y1, r, w = v
        return f'<rect x="{x0}" y="{y0}" width="{x1 - x0}" height="{y1 - y0}" rx="{r}" {STROKE} stroke-width="{w}"/>'
    if kind == "line":
        x0, y0, x1, y1, w = v
        return f'<line x1="{x0}" y1="{y0}" x2="{x1}" y2="{y1}" {STROKE} stroke-width="{w}"/>'
    if kind == "dot":
        return f'<circle cx="{v[0]}" cy="{v[1]}" r="{v[2]}" fill="#fff"/>'
    if kind == "ring":
        return f'<circle cx="{v[0]}" cy="{v[1]}" r="{v[2]}" {STROKE} stroke-width="{v[3]}"/>'
    cx, cy, r, a0, a1, w = v
    (x0, y0), (x1, y1) = arc_point(cx, cy, r, a0), arc_point(cx, cy, r, a1)
    large = 1 if (a1 - a0) % 360 > 180 else 0
    return f'<path d="M {x0:.2f} {y0:.2f} A {r} {r} 0 {large} 1 {x1:.2f} {y1:.2f}" {STROKE} stroke-width="{w}"/>'


def svg(name, shapes):
    body = "\n  ".join(svg_shape(s) for s in shapes)
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="0 0 64 64">\n'
            f"  <!-- FjordTalk {name} icon. Copyright (c) 2026 Frank Paul Silye."
            " SPDX-License-Identifier: Apache-2.0 -->\n  " + body + "\n</svg>\n")


def round_line(d, x0, y0, x1, y1, w, k):
    d.line([(x0 * k, y0 * k), (x1 * k, y1 * k)], fill=255, width=round(w * k))
    for x, y in ((x0, y0), (x1, y1)):
        r = w * k / 2
        d.ellipse((x * k - r, y * k - r, x * k + r, y * k + r), fill=255)


def outline_box(cx, cy, r, w, k):
    h = w / 2
    return ((cx - r - h) * k, (cy - r - h) * k, (cx + r + h) * k, (cy + r + h) * k)


def draw(d, shape, k):
    kind, *v = shape
    if kind == "rrect":
        x0, y0, x1, y1, r, w = v
        h = w / 2
        d.rounded_rectangle(((x0 - h) * k, (y0 - h) * k, (x1 + h) * k, (y1 + h) * k),
                            (r + h) * k, outline=255, width=round(w * k))
    elif kind == "line":
        round_line(d, *v, k)
    elif kind == "dot":
        cx, cy, r = v
        d.ellipse(((cx - r) * k, (cy - r) * k, (cx + r) * k, (cy + r) * k), fill=255)
    elif kind == "ring":
        d.ellipse(outline_box(v[0], v[1], v[2], v[3], k), outline=255, width=round(v[3] * k))
    else:
        cx, cy, r, a0, a1, w = v
        d.arc(outline_box(cx, cy, r, w, k), a0, a1, fill=255, width=round(w * k))
        for degrees in (a0, a1):  # round caps
            x, y = arc_point(cx, cy, r, degrees)
            d.ellipse(((x - w / 2) * k, (y - w / 2) * k, (x + w / 2) * k, (y + w / 2) * k),
                      fill=255)


def png(shapes):
    big = PNG_SIZE * SUPERSAMPLE
    mask = Image.new("L", (big, big), 0)
    d = ImageDraw.Draw(mask)
    for shape in shapes:
        draw(d, shape, big / 64)
    icon = Image.new("RGBA", (PNG_SIZE, PNG_SIZE), (255, 255, 255, 0))
    icon.putalpha(mask.resize((PNG_SIZE, PNG_SIZE), Image.LANCZOS))
    return icon


def main():
    (ROOT / "icons" / "glyphs").mkdir(parents=True, exist_ok=True)
    for name, shapes in GLYPHS.items():
        png(shapes).save(ROOT / "qml" / "images" / f"icon-{name}.png", optimize=True)
        (ROOT / "icons" / "glyphs" / f"icon-{name}.svg").write_text(svg(name, shapes))


if __name__ == "__main__":
    main()
