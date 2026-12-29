#!/usr/bin/env python3
# Copyright (c) 2026 Frank Paul Silye
# SPDX-License-Identifier: Apache-2.0
"""Render FjordTalk's own line icons (server, team, lock, ...) in the Sailfish OS style.

Each icon is described once on a 64x64 grid like the system's icon-m-*
icons: rounded outlines about 4 units thick. The script writes a white PNG
(qml/images/icon-<name>.png, 512 px, tinted in QML by LineIcon) and the
matching SVG (icons/glyphs/icon-<name>.svg). Only Pillow is required.

Usage: python3 tools/render-glyphs.py   (run from the repository root)
"""

import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
PNG_SIZE = 512
DIGIT_FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
SUPERSAMPLE = 4

# ("rrect", x0, y0, x1, y1, radius, stroke)  rounded rectangle outline
# ("line", x0, y0, x1, y1, stroke)           round caps
# ("dot", cx, cy, r)                         filled circle
# ("ring", cx, cy, r, stroke)                circle outline
# ("arc", cx, cy, r, start, end, stroke)     degrees, 0 = 3 o'clock, clockwise
# ("poly", [(x, y), ...], stroke)            closed outline, round joins
# ("num", x, y, size, "1")                   a bold digit, x/y its top left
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
    # A paper plane, pointing up and to the right: send.
    "send": [
        ("poly", [(6, 30), (58, 8), (40, 56), (29, 37)], 4), ("line", 29, 37, 58, 8, 4),
    ],
    # Two chain links: a web link.
    "link": [
        ("rrect", 4, 22, 36, 42, 10, 4), ("rrect", 28, 22, 60, 42, 10, 4),
    ],
    # A list with bullets.
    "list-bullet": [
        ("dot", 11, 16, 4), ("line", 24, 16, 58, 16, 4),
        ("dot", 11, 32, 4), ("line", 24, 32, 58, 32, 4),
        ("dot", 11, 48, 4), ("line", 24, 48, 58, 48, 4),
    ],
    # A smiling face: emoji.
    "emoji": [
        ("ring", 32, 32, 25, 4), ("dot", 23, 26, 3.5), ("dot", 41, 26, 3.5),
        ("arc", 32, 32, 14, 25, 155, 4),
    ],
    # A friendly robot head: an AI agent.
    "agent": [
        ("rrect", 10, 20, 54, 54, 9, 4), ("line", 32, 11, 32, 20, 4), ("dot", 32, 9, 4),
        ("dot", 23, 33, 4), ("dot", 41, 33, 4), ("line", 24, 45, 40, 45, 4),
        ("line", 4, 33, 4, 42, 4), ("line", 60, 33, 60, 42, 4),
    ],
    # A padlock: the app lock.
    "lock": [
        ("rrect", 12, 30, 52, 57, 7, 4), ("arc", 32, 21, 12, 180, 360, 4),
        ("line", 20, 21, 20, 30, 4), ("line", 44, 21, 44, 30, 4),
        ("dot", 32, 41, 4), ("line", 32, 43, 32, 48, 4),
    ],
    # A numbered list.
    "list-number": [
        ("num", 4, 7, 15, "1"), ("line", 24, 16, 58, 16, 4),
        ("num", 4, 23, 15, "2"), ("line", 24, 32, 58, 32, 4),
        ("num", 4, 39, 15, "3"), ("line", 24, 48, 58, 48, 4),
    ],
    # The chat's tool row (0.45). A paper clip: attach.
    "attach": [
        ("line", 42, 18, 42, 46, 4), ("arc", 32, 46, 10, 0, 180, 4),
        ("line", 22, 46, 22, 15, 4), ("arc", 29, 15, 7, 180, 360, 4),
        ("line", 36, 15, 36, 44, 4), ("arc", 32, 44, 4, 0, 180, 4),
        ("line", 28, 44, 28, 22, 4),
    ],
    # A camera with its lens.
    "camera": [
        ("rrect", 6, 20, 58, 52, 6, 4), ("ring", 32, 36, 9, 4),
        ("line", 22, 20, 26, 12, 4), ("line", 26, 12, 38, 12, 4), ("line", 38, 12, 42, 20, 4),
    ],
    # Two sparkles: write with AI.
    "ai": [
        ("poly", [(28, 8), (33, 25), (50, 30), (33, 35), (28, 52), (23, 35), (6, 30), (23, 25)], 4),
        ("line", 50, 42, 50, 58, 3.5), ("line", 42, 50, 58, 50, 3.5),
    ],
    # A clock: send later.
    "clock": [
        ("ring", 32, 32, 24, 4), ("line", 32, 32, 32, 18, 4), ("line", 32, 32, 42, 38, 4),
    ],
    # A flag: message priority.
    "flag": [
        ("line", 14, 8, 14, 58, 4), ("poly", [(14, 10), (50, 10), (42, 22), (50, 34), (14, 34)], 4),
    ],
    # "Aa": the rich text editor.
    "text-format": [
        ("line", 6, 52, 20, 12, 4), ("line", 20, 12, 34, 52, 4), ("line", 11, 38, 29, 38, 4),
        ("ring", 46, 43, 9, 4), ("line", 55, 32, 55, 52, 4),
    ],
    # A picture: a frame with the sun and hills.
    "picture": [
        ("rrect", 6, 12, 58, 52, 6, 4), ("dot", 20, 25, 5),
        ("line", 10, 48, 26, 32, 4), ("line", 26, 32, 36, 42, 4),
        ("line", 36, 42, 44, 34, 4), ("line", 44, 34, 54, 44, 4),
    ],
    # A sheet with a folded corner: a file.
    "file": [
        ("poly", [(16, 6), (38, 6), (50, 18), (50, 58), (16, 58)], 4),
        ("line", 38, 6, 38, 18, 4), ("line", 38, 18, 50, 18, 4),
    ],
    # A telephone handset: Calls.
    "phone": [
        ("poly", [(10, 16), (20, 8), (29, 21), (23, 28), (36, 41), (43, 35), (56, 44),
                  (48, 55), (36, 55), (22, 45), (12, 31)], 4),
    ],
    # A cloud: Nextcloud.
    "cloud": [
        ("line", 16, 48, 46, 48, 4), ("arc", 16, 38, 10, 90, 270, 4),
        ("arc", 31, 29, 13, 190, 340, 4), ("arc", 46, 37, 11, 270, 450, 4),
        ("line", 16, 28, 19, 27, 4),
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
    if kind == "poly":
        points = " ".join(f"{x},{y}" for x, y in v[0])
        return f'<polygon points="{points}" {STROKE} stroke-width="{v[1]}"/>'
    if kind == "num":
        x, y, size, digit = v
        return (f'<text x="{x}" y="{y + size}" font-family="sans-serif" font-weight="bold" '
                f'font-size="{size}" fill="#fff">{digit}</text>')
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
    elif kind == "poly":
        points, w = v
        for (x0, y0), (x1, y1) in zip(points, points[1:] + points[:1]):
            round_line(d, x0, y0, x1, y1, w, k)
    elif kind == "num":
        x, y, size, digit = v
        d.text((x * k, y * k), digit, fill=255, font=ImageFont.truetype(DIGIT_FONT, round(size * k)))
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
