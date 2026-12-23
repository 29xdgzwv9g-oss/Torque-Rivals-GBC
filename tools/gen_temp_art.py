#!/usr/bin/env python3
"""Temporary art for the track screen and the rivals: res/backdrops and four faces.

These are stand-ins until drawn art replaces them. Delete an entry here once
its PNG has been replaced, so this script never overwrites the real one.
Backdrops are 160x56, index 0-3. The top 32 rows are sky, under the track name;
the bottom 24 use a second palette. Colors are in backdrop_pals in src/gfx.c.
"""
import random

from PIL import ImageDraw

from gen_art import gen_portrait, new_img, put, save

FACES = {
    "razor": ("mohawk", "narrow", "scar"),
    "jinx": ("twintail", "big", "none"),
    "kage": ("slick", "shades", "mask"),
    "blitz": ("spiky", "visor", "jack"),
}


def sky(im, rnd, stars=14):
    """Dithered glow that rises from the skyline, with a few stars up high."""
    for y in range(12, 32):
        for x in range(160):
            if (x * 5 + y * 3) % 16 < (y - 12) * 0.55:
                put(im, x, y, 1)
    for _ in range(stars):
        put(im, rnd.randrange(160), rnd.randrange(14), 2)


def towers(d, rnd, low, high, step=(9, 18), lit=0.35):
    x = 0
    while x < 160:
        w = rnd.randrange(*step)
        top = rnd.randrange(high, low)
        d.rectangle([x, top, x + w - 2, 55], fill=1)
        for wy in range(max(top + 3, 33), 53, 4):
            for wx in range(x + 2, x + w - 3, 3):
                if rnd.random() < lit:
                    d.point([wx, wy], fill=3 if rnd.random() < 0.3 else 2)
        x += w


def harbor_loop(d, rnd):
    for x in (18, 112):                         # cranes over the water
        d.rectangle([x, 24, x + 3, 47], fill=1)
        d.line([x - 12, 26, x + 30, 26], fill=1, width=2)
        d.line([x + 1, 18, x + 28, 26], fill=1)
        d.line([x + 26, 28, x + 26, 38], fill=2)
        d.rectangle([x + 22, 38, x + 30, 42], fill=3)
    d.rectangle([50, 38, 104, 47], fill=1)      # a freighter
    d.polygon([(44, 42), (110, 42), (102, 49), (52, 49)], fill=2)
    d.rectangle([56, 33, 66, 41], fill=2)
    for y in (50, 53):
        for x in range(rnd.randrange(8), 160, 11):
            d.line([x, y, x + 5, y], fill=2 if y == 50 else 1)


def container_maze(d, rnd):
    for row in range(3):
        for i in range(-1, 8):
            x, y = i * 22 + row * 7, 48 - row * 8
            if row == 2 and i % 3 == 1:
                continue
            d.rectangle([x, y, x + 20, y + 7], fill=(2, 1, 3)[(i + row) % 3])
            for k in range(x + 3, x + 20, 3):
                d.line([k, y + 1, k, y + 6], fill=1 if (i + row) % 3 != 1 else 0)


def lantern_alley(d, rnd):
    for x, w in ((0, 34), (126, 34)):
        d.rectangle([x, 20, x + w, 55], fill=1)
        d.polygon([(x - 5, 22), (x + w // 2, 14), (x + w + 5, 22)], fill=1)
    d.rectangle([44, 40, 116, 55], fill=1)
    for i, x in enumerate(range(8, 156, 14)):
        y = 34 + (i % 2) * 5
        d.line([x, 32, x, y], fill=1)
        d.ellipse([x - 4, y, x + 4, y + 8], fill=2)
        d.rectangle([x - 1, y + 2, x + 1, y + 6], fill=3)


def red_gate_run(d, rnd):
    d.polygon([(0, 55), (30, 34), (66, 46), (96, 33), (134, 45), (159, 36), (159, 55)], fill=1)
    for x, h in ((56, 26), (12, 40), (124, 40)):    # torii, the middle one close by
        w = 48 if h == 26 else 24
        d.rectangle([x - 4, h, x + w + 4, h + 3], fill=2)
        d.rectangle([x, h + 7, x + w, h + 9], fill=2)
        for px in (x + 4, x + w - 7):
            d.rectangle([px, h + 3, px + 3, 55], fill=2)
    d.polygon([(72, 55), (78, 46), (83, 46), (89, 55)], fill=3)


def arcology_ring(d, rnd):
    towers(d, rnd, 48, 40, (7, 12), 0.2)
    d.ellipse([28, 26, 132, 52], outline=2, width=3)
    d.polygon([(66, 55), (76, 18), (84, 18), (94, 55)], fill=1)
    for y in range(34, 54, 4):
        d.line([76, y, 84, y], fill=3)
    d.arc([28, 26, 132, 52], 20, 160, fill=3, width=3)


def glass_highway(d, rnd):
    towers(d, rnd, 34, 20, (12, 24), 0.5)
    d.rectangle([0, 44, 159, 47], fill=3)
    d.rectangle([0, 48, 159, 49], fill=2)
    for x in range(10, 160, 28):
        d.rectangle([x, 50, x + 5, 55], fill=2)


def sludge_works(d, rnd):
    for x, top in ((14, 20), (30, 26), (118, 18), (138, 24)):
        d.polygon([(x, 55), (x + 2, top), (x + 9, top), (x + 11, 55)], fill=1)
        d.line([x + 2, top + 2, x + 9, top + 2], fill=2)
    d.ellipse([54, 32, 104, 66], fill=1)
    d.arc([54, 32, 104, 66], 190, 350, fill=2, width=2)
    d.rectangle([0, 50, 159, 55], fill=2)
    for x in range(4, 160, 13):
        d.ellipse([x, 47 + x % 3, x + 5, 52 + x % 3], fill=3)


def rust_spiral(d, rnd):
    for i in range(5):                          # a scrap tower with a ramp around it
        w = 70 - i * 12
        y = 48 - i * 6
        d.rectangle([80 - w // 2, y, 80 + w // 2, y + 7], fill=1)
        d.line([80 - w // 2, y + 6, 80 + w // 2, y + 1], fill=3 if i % 2 else 2, width=2)
    for x in (4, 20, 126, 142):
        h = rnd.randrange(38, 46)
        for y in range(h, 55, 5):
            d.rectangle([x, y, x + 13, y + 3], fill=2 if (x + y) % 3 else 1)


def zero_point(d, rnd):
    towers(d, rnd, 46, 34, (10, 16), 0.12)
    d.polygon([(58, 55), (72, 16), (88, 16), (102, 55)], fill=1)
    d.ellipse([66, 32, 94, 53], outline=3, width=3)     # his zero, over the city
    d.line([90, 33, 70, 52], fill=3, width=2)


BACKDROPS = [harbor_loop, container_maze, lantern_alley, red_gate_run, arcology_ring,
             glass_highway, sludge_works, rust_spiral, zero_point]

if __name__ == "__main__":
    for face, look in FACES.items():
        gen_portrait(face, *look)
    for n, draw in enumerate(BACKDROPS):
        art, chance = new_img(160, 56), random.Random(n + 1)
        sky(art, chance)
        draw(ImageDraw.Draw(art), chance)
        save(art, f"backdrops/{draw.__name__}.png")
