#!/usr/bin/env python3
"""Generate the placeholder PNG art in res/.

Every PNG is an indexed image with exactly 4 colors (index 0-3). The game
assigns the real colors with Game Boy Color palettes in src/palettes.c, so the
grays here only show which index each pixel uses:
    0 = darkest / transparent for sprites, 1 = dark, 2 = light, 3 = brightest

Replace any PNG in res/ with your own art of the same size and index layout,
then run `make`. You only need to re-run this script to reset the placeholders.
"""
import math
import os
import random

from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
RES = os.path.join(ROOT, "res")
GRAYS = [0, 0, 0, 85, 85, 85, 170, 170, 170, 255, 255, 255]

FONT = {
    " ": [".....", ".....", ".....", ".....", ".....", ".....", "....."],
    "!": ["..#..", "..#..", "..#..", "..#..", "..#..", ".....", "..#.."],
    '"': [".#.#.", ".#.#.", ".....", ".....", ".....", ".....", "....."],
    "#": [".#.#.", "#####", ".#.#.", ".#.#.", ".#.#.", "#####", ".#.#."],
    "$": ["..#..", ".####", "#.#..", ".###.", "..#.#", "####.", "..#.."],
    "%": ["##..#", "##..#", "...#.", "..#..", ".#...", "#..##", "#..##"],
    "&": [".##..", "#..#.", "#.#..", ".#...", "#.#.#", "#..#.", ".##.#"],
    "'": ["..#..", "..#..", ".....", ".....", ".....", ".....", "....."],
    "(": ["...#.", "..#..", ".#...", ".#...", ".#...", "..#..", "...#."],
    ")": [".#...", "..#..", "...#.", "...#.", "...#.", "..#..", ".#..."],
    "*": [".....", "..#..", "#.#.#", ".###.", "#.#.#", "..#..", "....."],
    "+": [".....", "..#..", "..#..", "#####", "..#..", "..#..", "....."],
    ",": [".....", ".....", ".....", ".....", "..##.", "..#..", ".#..."],
    "-": [".....", ".....", ".....", "#####", ".....", ".....", "....."],
    ".": [".....", ".....", ".....", ".....", ".....", "..##.", "..##."],
    "/": ["....#", "....#", "...#.", "..#..", ".#...", "#....", "#...."],
    "0": [".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###."],
    "1": ["..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."],
    "2": [".###.", "#...#", "....#", "..##.", ".#...", "#....", "#####"],
    "3": [".###.", "#...#", "....#", "..##.", "....#", "#...#", ".###."],
    "4": ["...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#."],
    "5": ["#####", "#....", "####.", "....#", "....#", "#...#", ".###."],
    "6": ["..##.", ".#...", "#....", "####.", "#...#", "#...#", ".###."],
    "7": ["#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..."],
    "8": [".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."],
    "9": [".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.."],
    ":": [".....", "..##.", "..##.", ".....", "..##.", "..##.", "....."],
    ";": [".....", "..##.", "..##.", ".....", "..##.", "..#..", ".#..."],
    "<": ["...#.", "..#..", ".#...", "#....", ".#...", "..#..", "...#."],
    "=": [".....", ".....", "#####", ".....", "#####", ".....", "....."],
    ">": [".#...", "..#..", "...#.", "....#", "...#.", "..#..", ".#..."],
    "?": [".###.", "#...#", "....#", "..##.", "..#..", ".....", "..#.."],
    "@": [".###.", "#...#", "#.###", "#.#.#", "#.###", "#....", ".###."],
    "A": [".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"],
    "B": ["####.", "#...#", "#...#", "####.", "#...#", "#...#", "####."],
    "C": [".###.", "#...#", "#....", "#....", "#....", "#...#", ".###."],
    "D": ["####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####."],
    "E": ["#####", "#....", "#....", "####.", "#....", "#....", "#####"],
    "F": ["#####", "#....", "#....", "####.", "#....", "#....", "#...."],
    "G": [".###.", "#...#", "#....", "#.###", "#...#", "#...#", ".####"],
    "H": ["#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"],
    "I": [".###.", "..#..", "..#..", "..#..", "..#..", "..#..", ".###."],
    "J": ["..###", "...#.", "...#.", "...#.", "...#.", "#..#.", ".##.."],
    "K": ["#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#"],
    "L": ["#....", "#....", "#....", "#....", "#....", "#....", "#####"],
    "M": ["#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"],
    "N": ["#...#", "#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#"],
    "O": [".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."],
    "P": ["####.", "#...#", "#...#", "####.", "#....", "#....", "#...."],
    "Q": [".###.", "#...#", "#...#", "#...#", "#.#.#", "#..#.", ".##.#"],
    "R": ["####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"],
    "S": [".####", "#....", "#....", ".###.", "....#", "....#", "####."],
    "T": ["#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."],
    "U": ["#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."],
    "V": ["#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#.."],
    "W": ["#...#", "#...#", "#...#", "#.#.#", "#.#.#", "#.#.#", ".#.#."],
    "X": ["#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#"],
    "Y": ["#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.."],
    "Z": ["#####", "....#", "...#.", "..#..", ".#...", "#....", "#####"],
    "[": [".###.", ".#...", ".#...", ".#...", ".#...", ".#...", ".###."],
    "\\": ["#....", "#....", ".#...", "..#..", "...#.", "....#", "....#"],
    "]": [".###.", "...#.", "...#.", "...#.", "...#.", "...#.", ".###."],
    "^": ["..#..", ".#.#.", "#...#", ".....", ".....", ".....", "....."],
    "_": [".....", ".....", ".....", ".....", ".....", ".....", "#####"],
}


def new_img(w, h):
    im = Image.new("P", (w, h), 0)
    im.putpalette(GRAYS)
    return im


def save(im, name):
    path = os.path.join(RES, name)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)
    print("wrote", os.path.relpath(path, ROOT))


def put(im, x, y, c):
    if 0 <= x < im.width and 0 <= y < im.height:
        im.putpixel((x, y), c)


# ---------------------------------------------------------------- font + UI
def gen_font():
    im = new_img(128, 32)
    for code in range(32, 96):
        g = FONT[chr(code)]
        n = code - 32
        ox, oy = (n % 16) * 8, (n // 16) * 8
        for y, row in enumerate(g):
            for x, ch in enumerate(row):
                if ch == "#":
                    put(im, ox + x + 2, oy + y + 1, 1)  # drop shadow
        for y, row in enumerate(g):
            for x, ch in enumerate(row):
                if ch == "#":
                    put(im, ox + x + 1, oy + y, 3)
    save(im, "font.png")


def gen_ui():
    # 16 UI tiles in a 128x8 strip, see UI_* in src/gfx.h
    im = new_img(128, 8)
    d = ImageDraw.Draw(im)

    def tile(n):
        return n * 8

    # 0 bar full, 1 bar empty, 13 bar half
    x = tile(0); d.rectangle([x, 1, x + 7, 6], fill=1); d.rectangle([x, 2, x + 7, 5], fill=3)
    x = tile(1); d.rectangle([x, 1, x + 7, 6], fill=1); d.rectangle([x, 2, x + 7, 5], fill=0)
    x = tile(13); d.rectangle([x, 1, x + 7, 6], fill=1); d.rectangle([x, 2, x + 3, 5], fill=3); d.rectangle([x + 4, 2, x + 7, 5], fill=0)
    # 2 box corner (top-left), 3 horizontal edge, 4 vertical edge
    x = tile(2); d.rectangle([x + 2, 2, x + 7, 3], fill=2); d.rectangle([x + 2, 2, x + 3, 7], fill=2); put(im, x + 2, 2, 3)
    x = tile(3); d.rectangle([x, 2, x + 7, 3], fill=2)
    x = tile(4); d.rectangle([x + 2, 0, x + 3, 7], fill=2)
    # 5 cursor arrow, drawn dot by dot so it stays symmetrical
    for yy, row in enumerate((".#......", ".##.....", ".###....", ".####...", ".###....", ".##.....", ".#......")):
        for xx, ch in enumerate(row):
            if ch == "#":
                put(im, tile(5) + xx, yy, 3)
    # 6 heat flame
    x = tile(6)
    pts = [(3, 0), (5, 2), (6, 5), (4, 7), (2, 7), (0, 5), (1, 3), (2, 4)]
    d.polygon([(x + a, b) for a, b in pts], fill=2)
    d.polygon([(x + 3, 3), (x + 4, 5), (x + 4, 6), (x + 2, 6), (x + 2, 5)], fill=3)
    # 7 strike X
    x = tile(7)
    d.line([x + 1, 1, x + 6, 6], fill=3, width=2); d.line([x + 6, 1, x + 1, 6], fill=3, width=2)
    # 8 pip full, 9 pip empty
    x = tile(8); d.ellipse([x + 1, 1, x + 6, 6], fill=3, outline=1)
    x = tile(9); d.ellipse([x + 1, 1, x + 6, 6], fill=0, outline=2)
    # 10 cred symbol (stylized C with bar)
    x = tile(10); d.arc([x + 1, 0, x + 6, 7], 40, 320, fill=3); d.line([x, 3, x + 5, 3], fill=2); d.line([x, 5, x + 5, 5], fill=2)
    # 11 solid, 12 empty heart, 15 full heart
    x = tile(11); d.rectangle([x, 0, x + 7, 7], fill=3)
    heart = (".##.##..", "#..#..#.", "#.....#.", "#.....#.", ".#...#..", "..#.#...", "...#....", "........")
    for yy, row in enumerate(heart):
        for xx, ch in enumerate(row):
            if ch == "#":
                put(im, tile(12) + xx, yy, 2)
                put(im, tile(15) + xx, yy, 2)
            elif "#" in row[:xx] and "#" in row[xx:] and (yy or xx != 3):
                put(im, tile(15) + xx, yy, 2)
    put(im, tile(15) + 2, 2, 3); put(im, tile(15) + 1, 2, 3); put(im, tile(15) + 2, 1, 3)
    # 14 neon line
    x = tile(14); d.line([x, 3, x + 7, 3], fill=3); d.line([x, 4, x + 7, 4], fill=2)
    save(im, "ui.png")


# One 8x8 picture per part, in the order of the ICON_* list in src/gfx.h.
ICONS = [
    "........ ..33.... .3333... ........ ....33.. ...3333. ........ ........",  # blaster
    "...33... ..3223.. ..3223.. ..3223.. .322223. .3.22.3. ...33... ........",  # missile
    "...3.... .3.3.3.. ..333... 3333333. ..333... .3.3.3.. ...3.... ........",  # mines
    "....33.. ...33... ..33.... .33333.. ...33... ..33.... .3...... ........",  # EMP
    "...3.... ...3.... ..323... .32223.. .32223.. .32223.. ..333... ........",  # oil
    "........ ........ 33333333 32222222 33333333 .33..... .33..... ........",  # rail gun
    "...3.... ..323... .3...3.. 32.3.23. .3...3.. ..323... ...3.... ........",  # attack
    "3..3.... 23.23... .23.23.. ..33.33. .23.23.. 23.23... 3..3.... ........",  # speed
    "3333333. 3222223. 3222223. 3222223. .32223.. ..323... ...3.... ........",  # armor
    "..333... 3333333. 3323233. 3322233. 3323233. 3333333. ..333... ........",  # engine
    "..333... .32223.. 32...23. 32.3.23. 32...23. .32223.. ..333... ........",  # tires
    ".3.3.3.. 33333333 32323232 32323232 32323232 33333333 ........ ........",  # ammo
    "..333... .3...3.3 3....333 3...333. 3....... .3...3.. ..333... ........",  # restock
    "33333333 3.3.3.33 33.3.3.3 3.3.3.33 33333333 3....... 3....... 3.......",  # next race
]


def gen_icons():
    im = new_img(128, 8)
    for n, icon in enumerate(ICONS):
        for y, row in enumerate(icon.split()):
            for x, ch in enumerate(row):
                if ch != ".":
                    put(im, n * 8 + x, y, int(ch))
    save(im, "icons.png")


# ---------------------------------------------------------------- sprites
def raster_car(img, ox, oy, angle_deg, enforcer=False):
    """Draw a top-down car facing angle_deg (0 = up, clockwise) in a 16x16 cell."""
    a = math.radians(angle_deg)
    ca, sa = math.cos(a), math.sin(a)
    grid = [[0] * 16 for _ in range(16)]
    hw, hl = (4.6, 7.2) if enforcer else (3.9, 7.0)
    for py in range(16):
        for px in range(16):
            x, y = px + 0.5 - 8, py + 0.5 - 8
            # inverse-rotate into car space (u = right, v = forward/up)
            u = x * ca + y * sa
            v = x * sa - y * ca
            c = 0
            if abs(u) <= hw and abs(v) <= hl:
                c = 2
                if (abs(u) > hw - 1.3) and (abs(abs(v) - 4.2) < 1.6):
                    c = 1  # wheels
                if -1.2 < v < 2.6 and abs(u) < hw - 1.2:
                    c = 3  # cockpit glass
                if enforcer and -3.6 < v < -2.0 and abs(u) < hw - 0.8:
                    c = 3  # light bar
                if v > hl - 1.2 and abs(u) > hw - 2.0:
                    c = 3  # headlights
                if v < -hl + 1.0:
                    c = 1  # spoiler
            grid[py][px] = c
    # outline
    out = [row[:] for row in grid]
    for py in range(16):
        for px in range(16):
            if grid[py][px] == 0:
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = px + dx, py + dy
                    if 0 <= nx < 16 and 0 <= ny < 16 and grid[ny][nx] in (2, 3):
                        out[py][px] = 1
                        break
    for py in range(16):
        for px in range(16):
            if out[py][px]:
                put(img, ox + px, oy + py, out[py][px])


def gen_sprites():
    # 8 cells per row, 16x16 each. See SPR_* in src/gfx.h for the cell list.
    im = new_img(128, 48)
    d = ImageDraw.Draw(im)
    cell = lambda n: ((n % 8) * 16, (n // 8) * 16)
    for i in range(5):
        x, y = cell(i)
        raster_car(im, x, y, i * 22.5)
        x, y = cell(5 + i)
        raster_car(im, x, y, i * 22.5, enforcer=True)
    rnd = random.Random(7)
    # 10, 11 explosion frames
    for f, n in enumerate((10, 11)):
        x, y = cell(n)
        r0 = 4 + f * 3
        for py in range(16):
            for px in range(16):
                dd = math.hypot(px - 7.5, py - 7.5) + rnd.uniform(-1.5, 1.5)
                if dd < r0 - 2:
                    put(im, x + px, y + py, 3)
                elif dd < r0:
                    put(im, x + px, y + py, 2)
                elif dd < r0 + 1.5 and rnd.random() < 0.6:
                    put(im, x + px, y + py, 1)
    # 12 oil slick
    x, y = cell(12)
    for py in range(16):
        for px in range(16):
            dd = math.hypot((px - 7.5) * 0.9, (py - 7.5) * 1.2) + rnd.uniform(-1.2, 1.2)
            if dd < 6:
                put(im, x + px, y + py, 1 if dd > 2.5 or (px + py) % 5 else 2)
    put(im, x + 6, y + 6, 3); put(im, x + 9, y + 8, 3)
    # 13 left: mine, right: crate (each 8x16, art centered vertically)
    x, y = cell(13)
    d.ellipse([x + 1, y + 5, x + 6, y + 10], fill=1, outline=1)
    d.ellipse([x + 2, y + 6, x + 5, y + 9], fill=2)
    put(im, x + 3, y + 7, 3)
    for sx, sy in ((x + 3, y + 3), (x + 3, y + 12), (x - 0, y + 7), (x + 7, y + 7)):
        put(im, sx, sy, 1)
    cx = x + 8
    d.rectangle([cx, y + 4, cx + 7, y + 11], fill=1)
    d.rectangle([cx + 1, y + 5, cx + 6, y + 10], fill=2)
    d.line([cx + 3, y + 6, cx + 3, y + 9], fill=3); d.line([cx + 4, y + 6, cx + 4, y + 9], fill=3)
    d.line([cx + 2, y + 7, cx + 5, y + 7], fill=3); d.line([cx + 2, y + 8, cx + 5, y + 8], fill=3)
    # 14 left: bullet, right: missile
    x, y = cell(14)
    d.ellipse([x + 2, y + 6, x + 5, y + 9], fill=2); put(im, x + 3, y + 7, 3); put(im, x + 4, y + 7, 3)
    cx = x + 8
    d.ellipse([cx + 1, y + 5, cx + 6, y + 10], fill=1); d.ellipse([cx + 2, y + 6, cx + 5, y + 9], fill=3)
    # 15 left: rail shot, right: spark
    x, y = cell(15)
    d.polygon([(x + 3, y + 3), (x + 6, y + 7), (x + 3, y + 12), (x + 1, y + 7)], fill=2)
    d.line([x + 3, y + 5, x + 3, y + 10], fill=3)
    cx = x + 8
    for dx, dy in ((0, -3), (0, 3), (-3, 0), (3, 0), (-2, -2), (2, 2), (2, -2), (-2, 2)):
        put(im, cx + 3 + dx, y + 7 + dy, 2)
    put(im, cx + 3, y + 7, 3)
    # 16 EMP ring
    x, y = cell(16)
    d.ellipse([x + 0, y + 0, x + 15, y + 15], outline=3)
    d.ellipse([x + 2, y + 2, x + 13, y + 13], outline=2)
    # 17 left: rain streak, right: Lucky Strike star
    x, y = cell(17)
    d.line([x + 5, y + 3, x + 2, y + 11], fill=2)
    put(im, x + 2, y + 11, 3)
    cx = x + 8
    d.line([cx + 3, y + 2, cx + 3, y + 13], fill=3); d.line([cx, y + 7, cx + 7, y + 7], fill=3)
    d.line([cx + 4, y + 4, cx + 4, y + 11], fill=2); d.rectangle([cx + 2, y + 6, cx + 5, y + 9], fill=3)
    # Four cells: pairs of 8x8 navigation arrows above transparent padding.
    arrows = (
        ("...11...", "..1331..", ".133331.", "13333331",
         "11133111", "..1331..", "..1331..", "..1111.."),
        (".1111111", ".1333331", "..133331", "...13331",
         "..133131", ".1331.11", "1331...1", ".11....."),
    )
    for i in range(8):
        x, y = cell(18 + i // 2)
        arrow = new_img(8, 8)
        for v, row in enumerate(arrows[i % 2]):
            for u, pixel in enumerate(row):
                if pixel != ".":
                    put(arrow, u, v, int(pixel))
        im.paste(arrow.rotate(-90 * (i // 2)), (x + 8 * (i % 2), y))
    save(im, "sprites.png")


# ---------------------------------------------------------------- track tiles
def gen_tracktiles():
    # 16 metatiles of 16x16, 8 per row. See MT_* in src/track.h.
    im = new_img(128, 32)
    d = ImageDraw.Draw(im)
    rnd = random.Random(42)
    cell = lambda n: ((n % 8) * 16, (n // 8) * 16)

    def road(n, seed):
        r = random.Random(seed)
        x, y = cell(n)
        d.rectangle([x, y, x + 15, y + 15], fill=1)
        for _ in range(14):
            put(im, x + r.randrange(16), y + r.randrange(16), r.choice((0, 2)))
        return x, y

    road(0, 1)
    x, y = road(1, 2)  # manhole
    d.ellipse([x + 4, y + 4, x + 11, y + 11], outline=0)
    d.line([x + 6, y + 7, x + 9, y + 7], fill=2); d.line([x + 6, y + 9, x + 9, y + 9], fill=2)
    # 2 rooftop
    x, y = cell(2)
    d.rectangle([x, y, x + 15, y + 15], fill=1)
    d.rectangle([x, y, x + 15, y + 15], outline=0)
    d.rectangle([x + 3, y + 3, x + 6, y + 6], fill=2, outline=0)
    d.line([x + 9, y + 10, x + 13, y + 10], fill=2); d.line([x + 9, y + 12, x + 13, y + 12], fill=2)
    put(im, x + 12, y + 4, 3)
    # 3 windows
    x, y = cell(3)
    d.rectangle([x, y, x + 15, y + 15], fill=1)
    for wy in range(2, 16, 4):
        for wx in range(2, 16, 4):
            d.rectangle([x + wx, y + wy, x + wx + 1, y + wy + 1], fill=3 if rnd.random() < 0.5 else 2)
    d.rectangle([x, y, x + 15, y + 15], outline=0)
    # 4 neon barrier: caution stripes
    x, y = cell(4)
    for py in range(16):
        for px in range(16):
            put(im, x + px, y + py, 3 if ((px + py) // 4) % 2 == 0 else 0)
    d.rectangle([x, y, x + 15, y + 15], outline=2)
    # 5 boost pad chevrons
    x, y = cell(5)
    d.rectangle([x, y, x + 15, y + 15], fill=1)
    for k in (2, 8):
        d.line([x + 2, y + k + 5, x + 8, y + k], fill=3, width=2)
        d.line([x + 8, y + k, x + 14, y + k + 5], fill=3, width=2)
    d.rectangle([x, y, x + 15, y + 15], outline=2)
    # 6 sludge
    x, y = cell(6)
    d.rectangle([x, y, x + 15, y + 15], fill=0)
    for _ in range(6):
        cx, cy, rr = rnd.randrange(4, 12), rnd.randrange(4, 12), rnd.randrange(2, 5)
        d.ellipse([x + cx - rr, y + cy - rr, x + cx + rr, y + cy + rr], fill=1)
    for _ in range(6):
        put(im, x + rnd.randrange(16), y + rnd.randrange(16), 2)
    d.line([x + 3, y + 6, x + 6, y + 4, x + 9, y + 4], fill=3)
    d.line([x + 10, y + 10, x + 12, y + 9], fill=2)
    # 7 electric hazard grid
    x, y = cell(7)
    d.rectangle([x, y, x + 15, y + 15], fill=0)
    for k in range(0, 16, 5):
        d.line([x + k, y, x + k, y + 15], fill=1); d.line([x, y + k, x + 15, y + k], fill=1)
    d.polygon([(x + u, y + v) for u, v in
               ((8, 1), (12, 1), (8, 6), (13, 6), (4, 14), (7, 9), (3, 9))], fill=2, outline=3)
    put(im, x + 11, y + 3, 2); put(im, x + 2, y + 12, 2)
    # 8 finish checker
    x, y = cell(8)
    for py in range(16):
        for px in range(16):
            put(im, x + px, y + py, 3 if ((px // 4) + (py // 4)) % 2 == 0 else 0)
    # 9 rough grating
    x, y = cell(9)
    d.rectangle([x, y, x + 15, y + 15], fill=0)
    for u in range(16):
        for v in range(16):
            if (u + v) % 5 == 0 or (u - v) % 5 == 0:
                put(im, x + u, y + v, 2 if (u + v) % 5 else 1)
    d.rectangle([x, y, x + 15, y + 15], outline=3)
    for _ in range(8):
        put(im, x + rnd.randrange(16), y + rnd.randrange(16), 2)
    # 10 crate spot
    x, y = road(10, 3)
    for k in range(2, 14, 3):
        put(im, x + k, y + 2, 3); put(im, x + k, y + 13, 3); put(im, x + 2, y + k, 3); put(im, x + 13, y + k, 3)
    # 11 road with neon studs
    x, y = road(11, 4)
    put(im, x + 7, y + 7, 3); put(im, x + 8, y + 8, 2)
    # 12 water / void
    x, y = cell(12)
    d.rectangle([x, y, x + 15, y + 15], fill=0)
    for wy in (3, 9, 14):
        for wx in range(0, 16, 6):
            d.line([x + wx, y + wy, x + wx + 2, y + wy - 1, x + wx + 4, y + wy], fill=1)
    put(im, x + 5, y + 6, 2); put(im, x + 12, y + 11, 2)
    # 13 rooftop neon sign
    x, y = cell(13)
    d.rectangle([x, y, x + 15, y + 15], fill=1, outline=0)
    d.rectangle([x + 2, y + 4, x + 13, y + 11], outline=3)
    for k in range(4, 12, 3):
        d.line([x + k, y + 6, x + k + 1, y + 9], fill=2)
    # 14 planter / tree
    x, y = cell(14)
    d.rectangle([x, y, x + 15, y + 15], fill=0)
    d.ellipse([x + 1, y + 1, x + 14, y + 14], fill=1)
    d.ellipse([x + 3, y + 2, x + 10, y + 9], fill=2)
    put(im, x + 5, y + 4, 3)
    # Gold dashed pit strip, dark inset and a bold service cross.
    x, y = cell(15)
    for u in range(0, 16, 4):
        d.rectangle([x + u, y, x + u + 3, y + 2], fill=2 if u % 8 else 3)
        d.rectangle([x + u, y + 13, x + u + 3, y + 15], fill=3 if u % 8 else 2)
    d.rectangle([x + 6, y + 4, x + 9, y + 11], fill=3)
    d.rectangle([x + 4, y + 6, x + 11, y + 9], fill=3)
    save(im, "tracktiles.png")


# ---------------------------------------------------------------- portraits
PORTRAITS = {
    # name: (hair style, eye style, accessory)
    "vance": ("swept", "narrow", "scar"),
    "sable": ("waves", "shades", "earring"),
    "hex": ("bob", "visor", "none"),
    "static": ("hood", "narrow", "mask"),
    "zero": ("long", "cyber", "collar"),
    "mama": ("bun", "narrow", "earring"),
    "sato": ("slick", "glasses", "tie"),
    "echo": ("shaved", "big", "jack"),
}


def gen_portrait(name, hair, eyes, acc):
    S = 4  # draw at 4x then downsample for smoother shapes
    W = 48 * S
    big = Image.new("L", (W, W), 0)
    d = ImageDraw.Draw(big)
    HAIR, SKIN, LINE = 170, 255, 85

    def P(*pts):
        return [(px * S, py * S) for px, py in pts]

    def E(x0, y0, x1, y1, fill):
        d.ellipse([x0 * S, y0 * S, x1 * S, y1 * S], fill=fill)

    # neck + shoulders
    d.rectangle(P((20, 34), (28, 42))[0] + P((28, 42))[0], fill=SKIN)
    d.polygon(P((6, 48), (12, 40), (36, 40), (42, 48)), fill=LINE)
    if acc == "scarf":
        d.polygon(P((14, 38), (34, 38), (36, 44), (12, 44)), fill=HAIR)
    if acc == "tie":
        d.polygon(P((22, 40), (26, 40), (25, 48), (23, 48)), fill=HAIR)
    if acc == "collar":
        d.polygon(P((15, 36), (33, 36), (35, 41), (13, 41)), fill=255)

    # back hair
    if hair in ("long", "twintail", "hood", "bun"):
        if hair == "hood":
            d.polygon(P((8, 44), (8, 18), (24, 4), (40, 18), (40, 44)), fill=LINE)
        else:
            d.polygon(P((10, 40), (11, 16), (24, 6), (37, 16), (38, 40)), fill=HAIR)
        if hair == "twintail":
            E(2, 16, 12, 38, HAIR); E(36, 16, 46, 38, HAIR)
        if hair == "bun":
            E(17, 1, 31, 12, HAIR)

    if hair == "waves":
        d.polygon(P((3, 45), (8, 30), (9, 15), (17, 6), (32, 6), (39, 14),
                    (40, 30), (46, 42), (31, 37), (24, 46), (14, 36)), fill=LINE)
        d.line(P((10, 34), (13, 25), (13, 15)), fill=HAIR, width=S)

    # face (anime: wide cheeks, pointed chin)
    d.polygon(P((13, 16), (35, 16), (35, 26), (30, 34), (24, 37), (18, 34), (13, 26)), fill=SKIN)
    E(13, 10, 35, 30, SKIN)

    # front hair
    if hair == "swept":
        d.polygon(P((12, 24), (8, 13), (12, 14), (6, 7), (17, 8), (14, 2),
                    (33, 6), (39, 11), (35, 23), (32, 13), (17, 16), (15, 13)), fill=LINE)
        d.polygon(P((12, 9), (20, 10), (17, 4), (31, 7), (34, 11), (21, 14)), fill=HAIR)
        d.polygon(P((7, 36), (19, 39), (23, 48), (13, 45)), fill=HAIR)
        d.polygon(P((41, 36), (29, 39), (25, 48), (35, 45)), fill=HAIR)
    elif hair == "waves":
        d.polygon(P((11, 25), (11, 12), (19, 4), (30, 4), (37, 13), (35, 21),
                    (29, 11), (20, 17), (23, 13), (15, 18)), fill=LINE)
        d.line(P((15, 13), (21, 7), (28, 6)), fill=HAIR, width=S)
    elif hair == "spiky":
        d.polygon(P((10, 22), (8, 12), (14, 10), (12, 3), (20, 7), (24, 1), (28, 7), (36, 3), (34, 10), (40, 12), (38, 22), (34, 15), (30, 18), (26, 13), (22, 18), (18, 13), (14, 18)), fill=HAIR)
    elif hair == "twintail" or hair == "long":
        d.polygon(P((12, 22), (12, 10), (24, 6), (36, 10), (36, 22), (32, 14), (27, 17), (24, 13), (20, 17), (16, 14)), fill=HAIR)
    elif hair == "mohawk":
        d.polygon(P((20, 12), (22, 0), (26, 0), (28, 12)), fill=HAIR)
        d.polygon(P((13, 16), (14, 11), (34, 11), (35, 16)), fill=LINE)
    elif hair == "bob":
        d.polygon(P((10, 30), (10, 12), (24, 5), (38, 12), (38, 30), (34, 30), (33, 16), (15, 16), (14, 30)), fill=HAIR)
    elif hair == "hood":
        d.polygon(P((13, 16), (24, 9), (35, 16), (30, 13), (18, 13)), fill=HAIR)
    elif hair == "bun":
        d.polygon(P((12, 18), (13, 10), (24, 7), (35, 10), (36, 18), (24, 13)), fill=HAIR)
    elif hair == "slick":
        d.polygon(P((12, 18), (12, 10), (20, 6), (36, 8), (36, 18), (30, 12), (16, 12)), fill=HAIR)
    elif hair == "shaved":
        d.polygon(P((13, 15), (15, 9), (24, 7), (33, 9), (35, 15), (24, 11)), fill=HAIR)
        d.line(P((16, 11), (20, 9)), fill=LINE, width=S)

    # eyes
    ey = 21
    if eyes == "visor":
        d.rectangle(P((13, ey - 1))[0] + P((35, ey + 4))[0], fill=HAIR)
        d.line(P((14, ey + 1), (34, ey + 1)), fill=255, width=S)
    else:
        for cx in (18, 30):
            if eyes == "big":
                E(cx - 3, ey - 3, cx + 3, ey + 4, LINE); E(cx - 2, ey - 2, cx, ey, 255)
            elif eyes == "narrow":
                d.polygon(P((cx - 4, ey), (cx + 3, ey - 1), (cx + 3, ey + 2), (cx - 3, ey + 2)), fill=LINE)
                E(cx, ey, cx + 1, ey + 1, 255)
            elif eyes == "cyber" and cx == 30:
                E(cx - 3, ey - 3, cx + 3, ey + 3, HAIR); E(cx - 1, ey - 1, cx + 1, ey + 1, 255)
            else:
                E(cx - 3, ey - 2, cx + 3, ey + 3, LINE); E(cx - 2, ey - 1, cx - 1, ey, 255)
            # brows
            d.line(P((cx - 4, ey - 5), (cx + 3, ey - 6 if cx < 24 else ey - 5)), fill=LINE, width=S)
        if eyes == "glasses":
            d.rectangle(P((13, ey - 3))[0] + P((22, ey + 4))[0], outline=LINE, width=S)
            d.rectangle(P((26, ey - 3))[0] + P((35, ey + 4))[0], outline=LINE, width=S)
            d.line(P((22, ey), (26, ey)), fill=LINE, width=S)
    if eyes == "shades":
        d.line(P((11, 20), (37, 20)), fill=HAIR, width=2*S)
        for x in (12, 25):
            d.polygon(P((x, 19), (x + 11, 20), (x + 9, 25), (x + 3, 25)), fill=LINE)
            d.line(P((x + 7, 20), (x + 4, 23)), fill=HAIR, width=S)
    # mouth
    if acc == "mask":
        d.polygon(P((14, 27), (34, 27), (32, 34), (24, 37), (16, 34)), fill=LINE)
        d.line(P((17, 30), (31, 30)), fill=HAIR, width=S)
    else:
        d.line(P((22, 31), (26, 31)), fill=LINE, width=S)
    if acc == "scar":
        d.line(P((31, 16), (28, 28)), fill=LINE, width=S)
    if acc == "earring":
        E(10, 26, 13, 29, 255)
    if acc == "jack":
        E(34, 20, 37, 24, LINE)
        d.line(P((36, 24), (40, 34)), fill=HAIR, width=S)

    small = big.resize((48, 48), Image.NEAREST)
    im = new_img(48, 48)
    for y in range(48):
        for x in range(48):
            v = small.getpixel((x, y))
            im.putpixel((x, y), {0: 0, 85: 1, 170: 2, 255: 3}[min((0, 85, 170, 255), key=lambda c: abs(c - v))])
    save(im, os.path.join("portraits", name + ".png"))


# ---------------------------------------------------------------- title logo
def gen_title():
    im = new_img(160, 48)
    scale = 3
    lines = ["TORQUE", "RIVALS"]
    for li, text in enumerate(lines):
        width = len(text) * 6 * scale - scale
        ox = (160 - width) // 2
        oy = 2 + li * 24
        for pass_ in (0, 1):
            for i, ch in enumerate(text):
                g = FONT[ch]
                for gy, row in enumerate(g):
                    for gx, c in enumerate(row):
                        if c != "#":
                            continue
                        for sy in range(scale):
                            for sx in range(scale):
                                X = ox + (i * 6 + gx) * scale + sx
                                Y = oy + gy * scale + sy
                                if pass_ == 0:
                                    for dx, dy in ((1, 1), (2, 2), (-1, 0), (1, 0), (0, -1), (0, 1)):
                                        if im.getpixel((min(max(X + dx, 0), 159), min(max(Y + dy, 0), 47))) == 0:
                                            put(im, X + dx, Y + dy, 1)
                                else:
                                    put(im, X, Y, 3 if sy < scale - 1 or gy < 3 else 2)
    save(im, "title.png")


if __name__ == "__main__":
    gen_font()
    gen_ui()
    gen_icons()
    gen_sprites()
    gen_tracktiles()
    for n, (h, e, a) in PORTRAITS.items():
        gen_portrait(n, h, e, a)
    gen_title()
