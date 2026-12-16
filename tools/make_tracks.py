#!/usr/bin/env python3
"""Generate src/tracks_a.c and src/tracks_b.c from simple track outlines.

Each track is a closed loop of corner points (in 16x16-pixel cells). The script
paints a road along the loop and decorates it. The output is a readable ASCII
map you can hand-edit directly in the .c files afterwards:

    #  building (solid)        %  neon barrier (solid)    W  water (solid)
    $  rooftop sign (solid)    T  planter (solid)
    .  road                    =  boost pad               ~  sludge (slow)
    !  electric hazard         :  rough grating           _  finish line
    +  ammo crate (max 4)      a-z  waypoints in driving order ('a' = finish line)
    1-4  starting grid         5  enforcer start          P  pit lane

Rules if you edit maps by hand: keep the border solid, keep waypoints on road
and in order, and keep width x height <= 2048 cells (max 64 on either side).
"""
import math
import os
import random

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")

# features: (segment, fraction along segment, lateral offset)
TRACKS = [
    dict(name="HARBOR LOOP", w=48, h=40, r=2, style="docks",
         pts=[(6, 7), (30, 7), (41, 14), (41, 32), (20, 32), (6, 24)],
         boost=[(0, 0.75), (3, 0.5)], crates=[(2, 0.5), (4, 0.6)], sludge=[], hazard=[]),
    dict(name="CONTAINER MAZE", w=48, h=40, r=2, style="docks",
         pts=[(5, 6), (42, 6), (42, 18), (24, 18), (24, 27), (42, 27), (42, 35), (5, 35)],
         boost=[(0, 0.7), (6, 0.5)], crates=[(3, 0.5), (7, 0.5)], sludge=[(1, 0.5, 1)], hazard=[]),
    dict(name="LANTERN ALLEY", w=48, h=40, r=2, style="kabuki",
         pts=[(8, 6), (40, 6), (40, 15), (30, 15), (30, 25), (40, 25), (40, 34), (8, 34), (8, 25), (18, 25), (18, 15), (8, 15)],
         boost=[(0, 0.6), (6, 0.5)], crates=[(3, 0.5), (9, 0.5)], sludge=[], hazard=[(6, 0.25, -1)]),
    dict(name="RED GATE RUN", w=56, h=36, r=2, style="kabuki",
         pts=[(5, 5), (50, 5), (50, 14), (39, 22), (50, 30), (5, 30), (5, 20), (14, 15), (5, 10)],
         boost=[(0, 0.5), (5, 0.4)], crates=[(2, 0.6), (5, 0.75)], sludge=[(0, 0.8, 1)], hazard=[(5, 0.2, -1)]),
    dict(name="ARCOLOGY RING", w=48, h=42, r=2, style="skyline",
         pts=[(16, 5), (32, 5), (43, 16), (43, 26), (32, 37), (16, 37), (5, 26), (5, 16)],
         boost=[(0, 0.6), (4, 0.5)], crates=[(2, 0.5), (6, 0.5)], sludge=[], hazard=[(3, 0.5, 1), (7, 0.5, -1)]),
    dict(name="GLASS HIGHWAY", w=64, h=32, r=2, style="skyline",
         pts=[(5, 5), (58, 5), (58, 26), (40, 26), (32, 15), (24, 26), (5, 26)],
         boost=[(0, 0.3), (0, 0.7), (5, 0.5)], crates=[(1, 0.5), (6, 0.5)], sludge=[], hazard=[(3, 0.4, 1), (4, 0.6, -1)]),
    dict(name="SLUDGE WORKS", w=48, h=40, r=2, style="undersink",
         pts=[(5, 5), (42, 5), (42, 34), (30, 34), (30, 15), (18, 15), (18, 34), (5, 34)],
         boost=[(0, 0.6), (4, 0.5)], crates=[(1, 0.5), (7, 0.5)],
         sludge=[(1, 0.3, -1), (3, 0.5, 1), (6, 0.5, -1)], hazard=[(5, 0.5, 1)]),
    dict(name="RUST SPIRAL", w=48, h=42, r=2, style="undersink",
         pts=[(24, 4), (43, 16), (36, 37), (12, 37), (5, 16)],
         boost=[(0, 0.5), (2, 0.5)], crates=[(1, 0.5), (3, 0.5)],
         sludge=[(1, 0.75, 1), (4, 0.5, -1)], hazard=[(2, 0.25, -1), (3, 0.75, 1)]),
    dict(name="ZERO POINT", w=64, h=32, r=2, style="zero",
         pts=[(5, 5), (28, 5), (34, 11), (58, 11), (58, 26), (36, 26), (30, 20), (24, 26), (5, 26)],
         boost=[(0, 0.6), (3, 0.5), (8, 0.5)], crates=[(2, 0.5), (8, 0.25)],
         sludge=[(4, 0.5, 1)], hazard=[(3, 0.25, -1), (6, 0.5, 1), (7, 0.5, -1)]),
]


def norm(dx, dy):
    l = math.hypot(dx, dy)
    return dx / l, dy / l


def build(t, seed):
    rnd = random.Random(seed)
    W, H, r = t["w"], t["h"], t["r"]
    g = [["#"] * W for _ in range(H)]
    pts = t["pts"]
    n = len(pts)
    segs = [(pts[i], pts[(i + 1) % n]) for i in range(n)]

    def setc(x, y, c):
        if 1 <= x < W - 1 and 1 <= y < H - 1:
            g[y][x] = c

    def seg_point(k, f, lat=0):
        (x0, y0), (x1, y1) = segs[k]
        dx, dy = norm(x1 - x0, y1 - y0)
        px, py = -dy, dx
        return (round(x0 + (x1 - x0) * f + px * lat), round(y0 + (y1 - y0) * f + py * lat))

    for (x0, y0), (x1, y1) in segs:
        steps = int(max(abs(x1 - x0), abs(y1 - y0)) * 4) + 1
        for s in range(steps + 1):
            fx = x0 + (x1 - x0) * s / steps
            fy = y0 + (y1 - y0) * s / steps
            for yy in range(round(fy) - r, round(fy) + r + 1):
                for xx in range(round(fx) - r, round(fx) + r + 1):
                    setc(xx, yy, ".")

    road = {(x, y) for y in range(H) for x in range(W) if g[y][x] == "."}

    def dist_to_road(x, y, maxd=4):
        for d in range(1, maxd + 1):
            for yy in range(y - d, y + d + 1):
                for xx in range(x - d, x + d + 1):
                    if (xx, yy) in road:
                        return d
        return maxd + 1

    style = t["style"]
    for y in range(H):
        for x in range(W):
            if g[y][x] == ".":
                continue
            d = dist_to_road(x, y)
            if d == 1:
                g[y][x] = "%"
            elif style == "docks" and d >= 3:
                g[y][x] = "W"
            elif style == "skyline" and d == 2 and rnd.random() < 0.35:
                g[y][x] = "T"
            elif rnd.random() < (0.10 if style == "kabuki" else 0.04):
                g[y][x] = "$"

    if style == "undersink":
        for (x, y) in road:
            edge = any((x + dx, y + dy) not in road for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            if edge and rnd.random() < 0.5:
                g[y][x] = ":"

    def patch(k, f, lat, ch, size=2):
        cx, cy = seg_point(k, f, lat)
        for yy in range(cy, cy + size):
            for xx in range(cx, cx + size):
                if (xx, yy) in road:
                    g[yy][xx] = ch

    for k, f, lat in t["sludge"]:
        patch(k, f, lat, "~")
    for k, f, lat in t["hazard"]:
        patch(k, f, lat, "!")
    for k, f in t["boost"]:
        for lat in (-1, 0, 1):
            x, y = seg_point(k, f, lat)
            g[y][x] = "="
    crates = 0
    for k, f in t["crates"]:
        for lat in (-1, 1):
            x, y = seg_point(k, f, lat)
            if crates < 4:
                g[y][x] = "+"
                crates += 1

    # finish line and grid on the first segment, which must be long and straight
    (x0, y0), (x1, y1) = segs[0]
    dx, dy = norm(x1 - x0, y1 - y0)
    px, py = -dy, dx
    sx, sy = round(x0 + dx * 7), round(y0 + dy * 7)
    # Extend the outer edge by one lane. Sample densely to keep diagonal
    # bays (Rust Spiral) continuous, with a barrier on the outside.
    for step in range(-16, 29):
        for offset in range(7, 14):
            x = round(sx + dx * step / 4 - px * offset / 4)
            y = round(sy + dy * step / 4 - py * offset / 4)
            assert 0 < x < W - 1 and 0 < y < H - 1
            setc(x, y, "P")
            for xx, yy in ((x-1, y), (x+1, y), (x, y-1), (x, y+1)):
                if g[yy][xx] in "#W$T":
                    g[yy][xx] = "%"
    for lat in range(-r + 1, r + 1):
        g[round(sy + py * lat)][round(sx + px * lat)] = "_"
    grid = [(-2, -1), (-2, 1), (-4, -1), (-4, 1), (-6, 0)]
    for i, (back, lat) in enumerate(grid):
        g[round(sy + dy * back + py * lat)][round(sx + dx * back + px * lat)] = str(i + 1)

    # waypoints: finish line, then every corner, splitting long sides
    wps = [(sx, sy)]

    def add_line(a, b, include_end=True):
        L = math.hypot(b[0] - a[0], b[1] - a[1])
        pieces = max(1, math.ceil(L / 10))
        for p in range(1, pieces + 1):
            if p == pieces and not include_end:
                break
            wps.append((round(a[0] + (b[0] - a[0]) * p / pieces), round(a[1] + (b[1] - a[1]) * p / pieces)))

    add_line((sx, sy), pts[1])
    for k in range(1, n):
        add_line(pts[k], pts[(k + 1) % n])
    assert len(wps) <= 26, (t["name"], len(wps))
    for i, (x, y) in enumerate(wps):
        g[y][x] = chr(ord("a") + i)
    for c in "12345":
        assert sum(row.count(c) for row in g) == 1
    assert sum(row.count("+") for row in g) == 4

    ang = round(math.atan2(dx, -dy) / (2 * math.pi) * 256) & 255
    return ["".join(row) for row in g], ang, len(wps)


HEADER = """/*
 * Track maps, generated by tools/make_tracks.py (safe to hand-edit).
 * Legend: # building, % barrier, W water, $ sign, T planter (all solid);
 *         . road, = boost, ~ sludge, ! hazard, : rough, _ finish line, P pit,
 *         + ammo crate, a-z waypoints in driving order, 1-4 grid, 5 enforcer.
 */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "track.h"

"""


def write_file(fname, suffix, items):
    out = [HEADER]
    for idx, (t, rows, ang, nwp) in items:
        out.append("/* %s: %dx%d, %d waypoints */\n" % (t["name"], t["w"], t["h"], nwp))
        out.append("static const char map%d[] =\n" % idx)
        for row in rows:
            out.append('    "%s"\n' % row)
        out.append(";\n\n")
    out.append("static const TrackSrc tracks[] = {\n")
    for idx, (t, rows, ang, nwp) in items:
        out.append('    { map%d, "%s", %d, %d, %d, 4 },\n' % (idx, t["name"], t["w"], t["h"], ang))
    out.append("};\n\n")
    out.append("""void track_copy_%s(uint8_t idx) BANKED {
    const TrackSrc *t = &tracks[idx];
    track_w = t->w;
    track_h = t->h;
    track_angle = t->angle;
    track_laps = t->laps;
    memcpy(track_map, t->map, (uint16_t)t->w * t->h);
}

void track_name_%s(uint8_t idx, char *out) BANKED {
    str_copy(out, tracks[idx].name);
}
""" % (suffix, suffix))
    path = os.path.join(ROOT, "src", fname)
    with open(path, "w") as f:
        f.write("".join(out))
    print("wrote", os.path.relpath(path, ROOT))


def main():
    built = []
    for i, t in enumerate(TRACKS):
        rows, ang, nwp = build(t, 100 + i)
        assert t["w"] * t["h"] <= 2048 and t["w"] <= 64 and t["h"] <= 64
        built.append((i, (t, rows, ang, nwp)))
    write_file("tracks_a.c", "a", [b for b in built if b[0] < 5])
    write_file("tracks_b.c", "b", [b for b in built if b[0] >= 5])
    for i, (t, rows, ang, nwp) in built:
        print(t["name"], "angle", ang, "waypoints", nwp)


if __name__ == "__main__":
    main()
