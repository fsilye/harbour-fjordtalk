#!/usr/bin/env python3
# Copyright (c) 2026 Frank Paul Silye
# SPDX-License-Identifier: Apache-2.0
"""Render the FjordTalk app icon.

One geometry description produces both the scalable SVG (icons/harbour-fjordtalk.svg,
used for Chum) and the launcher PNGs in every size Sailfish OS needs, plus the logo on the login page. Only Pillow is
required, so it runs without Inkscape or librsvg.

Usage: python3 tools/render-icon.py   (run from the repository root)
"""

from pathlib import Path

from PIL import Image, ImageDraw

NAME = "harbour-fjordtalk"
CANVAS = 1024
SIZES = (86, 108, 128, 172)
LOGO = 256
ROOT = Path(__file__).resolve().parent.parent

SKY_TOP = (18, 58, 107)
SKY_BOTTOM = (96, 170, 214)
WATER = (14, 52, 86)
BACK_RIDGE = (45, 104, 140)
FRONT_LEFT = (20, 66, 98)
FRONT_RIGHT = (26, 78, 112)
SHINE = (150, 205, 235)
BUBBLE = (255, 255, 255)
DOTS = (18, 58, 107)

CENTER = CANVAS / 2
RADIUS = 480
HORIZON = 640

BACK = [(32, 640), (250, 420), (360, 500), (512, 380), (660, 470), (780, 400), (992, 640)]
LEFT = [(32, 640), (32, 470), (180, 330), (330, 520), (430, 640)]
RIGHT = [(594, 640), (720, 500), (860, 300), (992, 470), (992, 640)]
SHINE_LINES = [(380, 700, 644, 700), (430, 760, 594, 760), (470, 820, 554, 820)]
TAIL = [(450, 330), (520, 330), (430, 400)]
BUBBLE_BOX = (300, 150, 724, 350)
DOT_Y = 250
DOT_XS = (420, 512, 604)
DOT_R = 30


def hexcol(rgb):
    return "#%02x%02x%02x" % rgb


def points(poly):
    return " ".join("%d,%d" % p for p in poly)


def svg():
    shine = "".join(
        '<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="%s" stroke-width="18" '
        'stroke-linecap="round"/>' % (*line, hexcol(SHINE))
        for line in SHINE_LINES
    )
    dots = "".join(
        '<circle cx="%d" cy="%d" r="%d" fill="%s"/>' % (x, DOT_Y, DOT_R, hexcol(DOTS))
        for x in DOT_XS
    )
    x0, y0, x1, y1 = BUBBLE_BOX
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {CANVAS} {CANVAS}">
<!-- FjordTalk app icon. Copyright (c) 2026 Frank Paul Silye. SPDX-License-Identifier: Apache-2.0 -->
<defs>
<linearGradient id="sky" x1="0" y1="0" x2="0" y2="1">
<stop offset="0" stop-color="{hexcol(SKY_TOP)}"/><stop offset="0.62" stop-color="{hexcol(SKY_BOTTOM)}"/>
</linearGradient>
<clipPath id="disc"><circle cx="{CENTER:g}" cy="{CENTER:g}" r="{RADIUS}"/></clipPath>
</defs>
<g clip-path="url(#disc)">
<rect width="{CANVAS}" height="{HORIZON}" fill="url(#sky)"/>
<rect y="{HORIZON}" width="{CANVAS}" height="{CANVAS - HORIZON}" fill="{hexcol(WATER)}"/>
<polygon points="{points(BACK)}" fill="{hexcol(BACK_RIDGE)}"/>
<polygon points="{points(LEFT)}" fill="{hexcol(FRONT_LEFT)}"/>
<polygon points="{points(RIGHT)}" fill="{hexcol(FRONT_RIGHT)}"/>
{shine}
</g>
<rect x="{x0}" y="{y0}" width="{x1 - x0}" height="{y1 - y0}" rx="100" fill="{hexcol(BUBBLE)}"/>
<polygon points="{points(TAIL)}" fill="{hexcol(BUBBLE)}"/>
{dots}
</svg>
"""


def gradient():
    img = Image.new("RGB", (CANVAS, CANVAS), WATER)
    draw = ImageDraw.Draw(img)
    for y in range(HORIZON):
        t = y / HORIZON
        draw.line(
            [(0, y), (CANVAS, y)],
            fill=tuple(int(a + (b - a) * t) for a, b in zip(SKY_TOP, SKY_BOTTOM)),
        )
    return img


def scene():
    img = gradient()
    draw = ImageDraw.Draw(img)
    draw.polygon(BACK, fill=BACK_RIDGE)
    draw.polygon(LEFT, fill=FRONT_LEFT)
    draw.polygon(RIGHT, fill=FRONT_RIGHT)
    for x0, y0, x1, y1 in SHINE_LINES:
        draw.line([(x0, y0), (x1, y1)], fill=SHINE, width=18)
    return img


def disc_mask():
    mask = Image.new("L", (CANVAS, CANVAS), 0)
    ImageDraw.Draw(mask).ellipse(
        (CENTER - RADIUS, CENTER - RADIUS, CENTER + RADIUS, CENTER + RADIUS), fill=255
    )
    return mask


def bubble(img):
    draw = ImageDraw.Draw(img)
    draw.rounded_rectangle(BUBBLE_BOX, radius=100, fill=BUBBLE + (255,))
    draw.polygon(TAIL, fill=BUBBLE + (255,))
    for x in DOT_XS:
        draw.ellipse((x - DOT_R, DOT_Y - DOT_R, x + DOT_R, DOT_Y + DOT_R), fill=DOTS + (255,))


def raster():
    out = Image.new("RGBA", (CANVAS, CANVAS), (0, 0, 0, 0))
    out.paste(scene(), (0, 0), disc_mask())
    bubble(out)
    return out


def main():
    (ROOT / "icons" / f"{NAME}.svg").write_text(svg())
    big = raster()
    big.resize((LOGO, LOGO), Image.LANCZOS).save(ROOT / "qml" / "images" / "logo.png")
    for size in SIZES:
        target = ROOT / "icons" / f"{size}x{size}" / f"{NAME}.png"
        big.resize((size, size), Image.LANCZOS).save(target)
    print("icons written")


if __name__ == "__main__":
    main()
