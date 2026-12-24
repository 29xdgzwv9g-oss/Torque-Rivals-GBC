#!/usr/bin/env python3
"""Check every picture in res/ before it goes into the game. `make` runs this.

    python3 tools/check_art.py          say what is wrong, and where
    python3 tools/check_art.py --fix    also repair what can be repaired safely

The Game Boy Color draws in 8x8 squares, and each square may use only one set of
four colors. In the PNG a set is one row of four in the palette: colors 0-3 are the
first set, 4-7 the second. png2asset does not complain about a wrong size, a stray
color or a mixed square, it just draws the wrong thing, so this looks first.

--fix works by color. It moves a square to a set that holds all of its colors, and
turns a full-color (RGB) picture back into an indexed one with the old palette from
git. It never changes how a pixel looks; what it cannot repair it reports.
"""
import io
import subprocess
import sys
from pathlib import Path

from PIL import Image

RES = Path(__file__).resolve().parent.parent / "res"
FACES = "vance sable sable_warm hex static zero razor jinx kage blitz".split()
DISTRICTS = "docks kabuki skyline undersink zero".split()


def boxes(rows, w=2, h=2):
    """Color set for each 8x8 square, from one digit per box of w x h squares."""
    return ["".join(c * w for c in row) for row in rows for _ in range(h)]


# file: (width, height, color sets, the set each square must use or None for any)
ART = {
    "font.png": (128, 32, 1, None),
    "ui.png": (128, 8, 1, None),
    "icons.png": (128, 8, 1, None),
    "arms.png": (240, 8, 1, None),
    "title.png": (160, 80, 4, None),
    "sprites.png": (128, 32, 3, boxes(["0000222100001110", "1111111111111111"], 1)),
    "cars.png": (80, 96, 6, boxes([str(n) * 5 for n in range(6)])),
    "tracktiles.png": (128, 16, 6, boxes(["00123145"])),
}
ART.update({f"portraits/{n}.png": (48, 48, 2, None) for n in FACES})
ART.update({f"districts/{n}.png": (128, 32, 4, boxes(["00011111", "23111111"])) for n in DISTRICTS})
ART.update({f"{p.parent.name}/{p.name}": (160, 56, 2, None) for p in RES.glob("backdrops/*.png")})
ART.update({f"endings/{n}.png": (160, 96, 6, None) for n in ("golden", "taillights", "ash", "throne")})
ART.update({f"{p.parent.name}/{p.name}": (48, 48, 1, None) for p in RES.glob("duel/*.png")})


def colors(im):
    """The palette as the Game Boy sees it: 32 steps of red, green and blue."""
    p = im.getpalette("RGB") or []
    return [tuple(v >> 3 for v in p[i:i + 3]) for i in range(0, len(p), 3)]


def old_palette(name):
    data = subprocess.run(["git", "show", f"HEAD:res/{name}"], cwd=RES, capture_output=True).stdout
    return Image.open(io.BytesIO(data)).getpalette("RGB") if data else None


def check(name, fix):
    w, h, sets, layout = ART[name]
    path = RES / name
    if not path.exists():
        return ["the file is missing"]
    im = Image.open(path)
    im.load()
    if im.size != (w, h):
        return [f"it is {im.width} x {im.height} pixels, but must be {w} x {h}"]
    changed = False
    if im.mode != "P":
        pal = old_palette(name) if fix else None
        if not pal:
            return ["it is not in Indexed color. In Aseprite: Sprite > Color Mode > Indexed"]
        known = [tuple(v >> 3 for v in pal[i:i + 3]) for i in range(0, len(pal), 3)][:sets * 4]
        rgb, out = im.convert("RGB"), Image.new("P", im.size)
        for y in range(h):
            for x in range(w):
                c = tuple(v >> 3 for v in rgb.getpixel((x, y)))
                if c not in known:
                    return [f"the color at x {x}, y {y} is not one of this picture's {sets * 4} colors"]
                out.putpixel((x, y), known.index(c))
        out.putpalette(pal[:sets * 12])
        im, changed = out, True
    pal, px, bad = colors(im), im.load(), []
    if len(pal) < sets * 4:
        return [f"its palette has {len(pal)} colors, but needs {sets * 4}, in the original order"]
    for ty in range(h // 8):
        for tx in range(w // 8):
            spots = [(x, y) for y in range(ty * 8, ty * 8 + 8) for x in range(tx * 8, tx * 8 + 8)]
            used = {px[s] for s in spots}
            want = int(layout[ty][tx]) if layout else None
            rows = {i // 4 for i in used}
            if len(rows) == 1 and max(rows) < sets and want in (None, *rows):
                continue
            if fix:
                need = {pal[i] for i in used}
                for r in range(sets) if want is None else [want]:
                    row = pal[r * 4:r * 4 + 4]
                    if need <= set(row):
                        for s in spots:
                            px[s] = r * 4 + row.index(pal[px[s]])
                        changed = True
                        break
                else:
                    bad.append((tx, ty, want))
            else:
                bad.append((tx, ty, want))
    if changed and not bad:
        im.putpalette(im.getpalette("RGB")[:sets * 12])
        im.save(path)
        print(f"FIXED res/{name}")
    return [f"the 8x8 square at x {x * 8}, y {y * 8} must use only colors "
            + (f"{s * 4} to {s * 4 + 3}" if s is not None else "from one row of four in the palette")
            for x, y, s in bad]


def main():
    fix, wrong = "--fix" in sys.argv[1:], 0
    for name in ART:
        for problem in check(name, fix)[:6]:
            print(f"res/{name}: {problem}")
            wrong += 1
    if wrong:
        print("Art check failed." + ("" if fix else " Try: python3 tools/check_art.py --fix"))
        sys.exit(1)
    print(f"Art check passed: {len(ART)} pictures.")


if __name__ == "__main__":
    main()
