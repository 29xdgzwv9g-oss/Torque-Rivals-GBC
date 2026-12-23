#!/usr/bin/env python3
"""Build the printed manual, game box and cartridge tray as PDFs in build/print/.

    make && python3 tools/make_print.py

The words live in print/manual.html and print/box.html, the look in print/print.css.
Prices come from data/balance.json, and the art, maps and screenshots from the
current game, so run this again after the game changes.
Needs PyBoy, Pillow and PyMuPDF (pip install pyboy pillow pymupdf) and Chromium
(set CHROME to its path if it is not found).
"""
import base64
import io
import json
import os
import re
import shutil
import subprocess
from pathlib import Path

import pymupdf as fitz
from PIL import Image, ImageColor

from gbtest import GARAGE, STORY, Game, resume

ROOT = Path(__file__).parents[1]
OUT = ROOT / "build/print"
CHROME = os.environ.get("CHROME") or next(
    (p for p in ("/opt/pw-browsers/chromium", *map(shutil.which, ("chromium", "google-chrome", "chrome"))) if p),
    "chromium")

# ---- sizes in mm. Change BOX here if a real box measures differently.
BOX = dict(w=125, h=125, d=23)
LID_TUCK, FLAP, GLUE = 14, 30, 12
CART = dict(w=57, h=65, t=8)
PAGE = dict(w=85, h=115)
BLEED = 3
LETTER, TABLOID = (279.4, 215.9), (431.8, 279.4)

NIGHT, DEEP, SLATE, ICE, GOLD = "#081020", "#283850", "#486080", "#d8f0ff", "#e8b858"
CYAN, CORAL = "#40d0d8", "#ff4840"
ROAD = (NIGHT, DEEP, "#587088", ICE)
CARS = dict(vance=(NIGHT, "#f85030", "#ffe088"), sable=(NIGHT, "#40c8f8", ICE), volt=(NIGHT, "#d058e8", "#ffd8f8"),
            razor=("#0f0f19", "#9696aa", "#ffffff"), jinx=("#140028", "#823cff", "#e6d2ff"),
            kage=("#000000", "#3c3c46", "#ff2828"), blitz=("#000028", "#285aff", "#c8dcff"),
            zero=("#1e001e", "#f0f0fa", "#ff3ca0"), enforcer=("#000019", "#1e2d64", "#ff3232"),
            brute=("#101808", "#688838", "#e8d878"), stiletto=("#281000", "#ffd028", "#ffffe8"))
FACES = dict(vance=("#c84830", "#ffd098"), sable=(GOLD, ICE), zero=(ICE, GOLD), hex=("#d068d8", ICE))


# ---------------------------------------------------------------- game art
def art(name, colors, cell=None, size=16):
    """A res/ image in the given four colors (None is transparent), or one cell of it."""
    im = Image.open(ROOT / f"res/{name}.png")
    if cell is not None:
        cols = im.width // size
        x, y = cell % cols * size, cell // cols * size
        im = im.crop((x, y, x + size, y + size))
    out = Image.new("RGBA", im.size)
    rgba = [ImageColor.getrgb(c) + (255,) if c else (0, 0, 0, 0) for c in colors]
    out.putdata([rgba[p] for p in im.tobytes()])
    return out


def car(who, cell=4):
    heavy = 5 if who in ("enforcer", "brute") else 0
    return art("sprites", (None, *CARS[who]), cell + heavy)


def data_uri(im, scale=8):
    buf = io.BytesIO()
    im.resize((im.width * scale, im.height * scale), Image.NEAREST).save(buf, "PNG")
    return "data:image/png;base64," + base64.b64encode(buf.getvalue()).decode()


def scene(w, h, cars, fade=0):
    """A street seen from above, heading up the page, built from the game's own tiles."""
    walls = (NIGHT, "#282040", "#806898", GOLD)
    neon = (NIGHT, "#185868", CYAN, ICE)
    im = Image.new("RGBA", (w, h), NIGHT)
    left = (w % 32) // 2 - 16
    cols = range(left, w, 16)
    n = len(cols)
    edge = 2 if n < 14 else 3
    for i, x in enumerate(cols):
        for j, y in enumerate(range(h - 16, -16, -16)):
            side = min(i, n - 1 - i)
            if side < edge:
                tile, pal = (3 if (i * 5 + j * 3) % 7 < 2 else 2), walls
            elif side == edge:
                tile, pal = 4, neon
            elif j == 1:
                tile, pal = 8, (NIGHT, SLATE, "#a0c0d0", "#ffffff")
            elif j in (6, 10) and side == n // 2 - 1:
                tile, pal = 5, neon
            else:
                tile, pal = (1 if (i * 7 + j * 11) % 19 == 0 else 0), ROAD
            t = art("tracktiles", pal, tile)
            im.paste(t, (x, y))
    for who, x, y, cell in cars:
        c = car(who, cell).resize((32, 32), Image.NEAREST)
        im.alpha_composite(c, (int(x * w) - 16, int(y * h) - 16))
    if fade:                                # dither the top to night, for the logo
        bayer = (0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5)
        px, night = im.load(), ImageColor.getrgb(NIGHT) + (255,)
        solid, end = fade * h * 0.72, fade * h
        for y in range(int(end)):
            for x in range(w):
                if (y // 2 * 2 - solid) / (end - solid) * 16 <= bayer[(y // 2 % 4) * 4 + x // 2 % 4]:
                    px[x, y] = night
    return im


TRACKS = []


def load_tracks():
    src = "".join((ROOT / f"src/tracks_{n}.c").read_text() for n in "ab")
    maps = ["".join(re.findall(r'"(.*?)"', m)) for m in re.findall(r"map\d\[\] =\n(.*?);", src, re.S)]
    for m, name, w in re.findall(r'\{ map(\d), "(.*?)", (\d+),', src):
        TRACKS.append((name, maps[int(m)], int(w)))


def track_map(i):
    """The course as a small picture, cropped to the road."""
    _, cells, w = TRACKS[i]
    color = {"P": "#ffd880", "=": CYAN, "~": "#78b048", "!": CORAL, "+": "#0090ff", "_": NIGHT, "%": "#ffffff"}
    solid = "W#$T"
    im = Image.new("RGBA", (w, len(cells) // w))
    im.putdata([(0, 0, 0, 0) if c in solid else ImageColor.getrgb(color.get(c, SLATE)) + (255,) for c in cells])
    im = im.crop(im.getbbox())
    canvas = Image.new("RGBA", (max(im.width, 46), max(im.height, 37)))
    canvas.paste(im, ((canvas.width - im.width) // 2, (canvas.height - im.height) // 2))
    return canvas


def screenshots():
    shots = {}

    def snap(g, name):
        g.pb.tick(1, True)
        shots[name] = g.pb.screen.image.convert("RGB").copy()

    with resume(race=3, hearts=3, twist=[0, 1, 2, 4, 1, 2, 3, 4, 1, 0]) as g:
        snap(g, "brief4")
        g.press("a")
        snap(g, "dare")
        g.press("a")
        for _ in range(200):
            if g.sym("hud_split"):
                break
            g.tick(1)
        g.tick(135)
        g.pb.button_press("a")
        for k in range(8):                  # gas held, a shot every other beat
            g.tick(35)
            if k % 2:
                g.pb.button_press("b")
            g.tick(3)
            snap(g, "race")
            g.pb.button_release("b")
    with resume(step=GARAGE, race=2, mods=[255] * 3, cred=[44, 1]) as g:
        snap(g, "garage")
    with resume(step=STORY, race=5, hearts=4, cred=[244, 1]) as g:
        snap(g, "story")
    with Game() as g:
        snap(g, "title")
        g.press("a", "a")
        while "SABLE" not in g.text(1):
            g.press("a")
        snap(g, "brief")
    return shots


def images():
    im = screenshots()
    im["cover"] = scene(182, 242, [("vance", .37, .62, 0), ("sable", .63, .56, 0), ("razor", .60, .76, 0)], .45)
    im["back"] = scene(182, 242, [("enforcer", .5, .36, 0)])
    dark = Image.new("RGBA", im["back"].size, NIGHT)
    im["back"].paste(dark.crop((0, 140, 182, 242)), (0, 140))
    im["front"] = scene(262, 262, [("vance", .40, .73, 0), ("sable", .61, .68, 0), ("zero", .50, .585, 0),
                                   ("jinx", .64, .84, 0), ("razor", .35, .86, 0)], .52)
    im["logo"] = art("title", (None, SLATE, GOLD, ICE))
    for who, (hair, skin) in FACES.items():
        im["p_" + who] = art("portraits/" + who, (SLATE, NIGHT, hair, skin))
    for who in CARS:
        im["c_" + who] = car(who)
    neon = (NIGHT, "#185868", CYAN, ICE)
    im["t_boost"] = art("tracktiles", neon, 5)
    im["t_sludge"] = art("tracktiles", (NIGHT, "#305840", "#78b048", "#d8f880"), 6)
    im["t_hazard"] = art("tracktiles", (NIGHT, "#681830", CORAL, "#ffe8b8"), 7)
    im["t_pit"] = art("tracktiles", (NIGHT, "#584020", GOLD, "#ffd880"), 15)
    crate = Image.new("RGBA", (16, 16), DEEP)
    crate.alpha_composite(art("sprites", (None, "#001e3c", "#00beff", "#ffffff"), 13).crop((8, 0, 16, 16)), (4, 0))
    im["t_crate"] = crate
    return im


# ---------------------------------------------------------------- page building
def pixel_text(text, color, mm):
    """The game's font as vector squares, `mm` tall per 7-pixel capital."""
    font = Image.open(ROOT / "res/font.png")
    path, x0 = [], 0
    for ch in text.upper():
        n = ord(ch) - 32
        for y in range(8):
            run = 0
            for x in range(9):
                on = x < 8 and font.getpixel((n % 16 * 8 + x, n // 16 * 8 + y)) == 3
                if on:
                    run += 1
                elif run:
                    path.append(f"M{x0 + x - run} {y}h{run}v1h-{run}z")
                    run = 0
        x0 += 8
    s = mm / 7
    return (f'<svg class="px" role="img" aria-label="{text}" viewBox="0 0 {x0} 8" style="width:{x0 * s:.3f}mm;'
            f'height:{8 * s:.3f}mm;margin-inline:auto" fill="{color}"><path d="{"".join(path)}"/></svg>')


def controls():
    def label(x, y, text, what, anchor="start"):
        return (f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-size="2.5" font-weight="700">{text}</text>'
                f'<text x="{x}" y="{y + 2.9}" text-anchor="{anchor}" font-size="2.4">{what}</text>')
    line = '<path d="{}" fill="none" stroke="#486080" stroke-width=".25"/>'.format
    return f'''<svg viewBox="0 0 75 39" style="width:75mm;height:39mm" font-family="Barlow" fill="{NIGHT}">
<path d="M17 1h41v31q0 6-6 6H23q-6 0-6-6z" fill="{DEEP}"/>
<path d="M25.2 9h4.6v4.7h4.7v4.6h-4.7V23h-4.6v-4.7h-4.7v-4.6h4.7z" fill="{ICE}"/>
<circle cx="52" cy="13" r="3" fill="{GOLD}"/><circle cx="44.4" cy="17" r="3" fill="{GOLD}"/>
<text x="52" y="14.1" text-anchor="middle" font-size="3.2" font-weight="700">A</text>
<text x="44.4" y="18.1" text-anchor="middle" font-size="3.2" font-weight="700">B</text>
<rect x="29.5" y="29" width="6" height="2" rx="1" fill="{ICE}"/><rect x="38.5" y="29" width="6" height="2" rx="1" fill="{ICE}"/>
{line("M27.5 10.5V5H15")}{line("M22 16H15")}{line("M27.5 21.5V26H15")}{line("M55 13H60")}{line("M44.4 20V24H60")}{line("M32.5 31V34.5H15")}{line("M41.5 31V34.5H60")}
{label(14, 4.6, "Up", "Turbo", "end")}{label(14, 15, "Left, Right", "Steer", "end")}{label(14, 25, "Down", "Drop trap", "end")}{label(14, 33.6, "Select", "Retire", "end")}
{label(61, 12, "A", "Gas")}{label(61, 23, "B", "Fire")}{label(61, 33.6, "Start", "Pause")}</svg>'''


def cars(balance):
    about = {
        "crossfire": ("vance", "All-rounder. Every hit you land fills your turbo."),
        "brute": ("brute", "A tank. Ram cars to wreck them, and don't slow down."),
        "stiletto": ("stiletto", "Fast and fragile. Slides charge almost twice as fast."),
        "volt": ("volt", "Hex's car. Far more Lucky Strikes. You have to earn it."),
    }
    gun = dict(blaster="Blaster", missile="Missile", rail="Rail gun", mines="mines", oil="oil", emp="EMP")
    out = []
    for key, (color, text) in about.items():
        st = balance["rides"][key]
        bars = "".join(
            f'<span style="font:600 6.4pt/7.6pt BarlowC">{n}</span><svg viewBox="0 0 25 3" style="width:15mm;height:1.8mm;align-self:center">'
            + "".join(f'<rect x="{i * 5}" width="4.3" height="3" fill="{GOLD if i < st[k] else "#d5dee8"}"/>' for i in range(5))
            + "</svg>" for n, k in (("Speed", "speed"), ("Armor", "armor"), ("Grip", "handling"), ("Ammo", "ammo")))
        out.append(f'<div class="car" style="margin-bottom:5mm"><div>{{{{img:c_{color}|14}}}}</div><div>'
                   f'<h3 style="margin-top:0">{key.title()}</h3><p>{text} {gun[st["front"]]} and {gun[st["rear"]]}.</p>'
                   f'<div style="display:grid;grid-template-columns:8mm 18mm 8mm 18mm;margin-top:.9mm">{bars}</div></div></div>')
    return "".join(out)


def fill(html, balance, im):
    def one(m):
        tag = m[1]
        if tag == "controls":
            return controls()
        if tag == "cars":
            return fill(cars(balance), balance, im)
        kind, _, rest = tag.partition(":")
        if kind == "px":
            text, color, mm = rest.split("|")
            return pixel_text(text, color, float(mm))
        if kind in ("img", "map"):
            name, mm = rest.split("|")
            pic = track_map(int(name)) if kind == "map" else im[name]
            return f'<img alt="" src="{data_uri(pic)}" style="width:{mm}mm;margin-inline:auto">'
        value = balance
        for part in tag.split("."):
            value = value[part]                 # a KeyError here means balance.json renamed something
        return str(value)
    html = re.sub(r"<!--.*?-->", "", html, flags=re.S)
    return re.sub(r"\{\{(.*?)\}\}", one, html)


def pdf(name, body, w, h):
    css = (ROOT / "print/print.css").read_text().replace("PRINT", (ROOT / "print").as_uri())
    page = OUT / f"{name}.html"
    page.write_text(f'<!doctype html><meta charset="utf-8"><title>{name}</title><style>{css}'
                    f'@page{{size:{w}mm {h}mm;margin:0}}</style>{body}')
    target = OUT / f"{name}.pdf"
    target.unlink(missing_ok=True)
    subprocess.run([CHROME, "--headless", "--no-sandbox", "--disable-gpu", "--no-pdf-header-footer",
                    f"--print-to-pdf={target}", page.as_uri()], check=True, capture_output=True)
    page.unlink()
    return fitz.open(stream=target.read_bytes(), filetype="pdf")


MM = 72 / 25.4


def rect(x, y, w, h):
    return fitz.Rect(x * MM, y * MM, (x + w) * MM, (y + h) * MM)


def ruler(page, x, y, note):
    """A 5 cm line, to catch a printer that shrinks to fit."""
    p = lambda a, b: fitz.Point(a * MM, b * MM)
    page.draw_line(p(x, y), p(x + 50, y), width=.6)
    for i in range(6):
        page.draw_line(p(x + i * 10, y - 1.5), p(x + i * 10, y + 1.5), width=.6)
    page.insert_text(p(x + 53, y + 1), "This line is 5 cm long. If yours isn't, print again at 100% (actual size). " + note, fontsize=7.5)


def manual(balance, im):
    src = pdf("manual", fill((ROOT / "print/manual.html").read_text(), balance, im),
              PAGE["w"] + 2 * BLEED, PAGE["h"] + 2 * BLEED)
    n, w, h = len(src), PAGE["w"], PAGE["h"]
    assert n % 4 == 0, f"{n} pages: a stapled booklet needs a multiple of 4"
    for i, page in enumerate(src, 1):       # the last centimeter belongs to the page number
        late = [t[4] for t in page.get_text("words") if t[3] > (BLEED + h - 9.5) * MM and t[4] != str(i)]
        assert not late or i in (1, n), f"page {i} is too full: {' '.join(late)}"
    screen = fitz.open()
    for i in range(n):
        screen.new_page(width=w * MM, height=h * MM).show_pdf_page(rect(0, 0, w, h), src, i, clip=rect(BLEED, BLEED, w, h))
    screen.save(OUT / "manual.pdf", garbage=4, deflate=True)

    sheets = fitz.open()
    sw, sh = LETTER
    x, y = sw / 2, (sh - h) / 2
    for i in range(n // 4):
        for side, (a, b) in enumerate(((n - 1 - 2 * i, 2 * i), (2 * i + 1, n - 2 - 2 * i))):
            page = sheets.new_page(width=sw * MM, height=sh * MM)
            full = (w + BLEED, h + 2 * BLEED)
            page.show_pdf_page(rect(x - w - BLEED, y - BLEED, *full), src, a, clip=rect(0, 0, *full))
            page.show_pdf_page(rect(x, y - BLEED, *full), src, b, clip=rect(BLEED, 0, *full))
            for cx in (x - w, x + w):
                for y0, y1 in ((y - 9, y - 4), (y + h + 4, y + h + 9)):
                    page.draw_line((cx * MM, y0 * MM), (cx * MM, y1 * MM), width=.4)
            for cy in (y, y + h):
                for x0, x1 in ((x - w - 9, x - w - 4), (x + w + 4, x + w + 9)):
                    page.draw_line((x0 * MM, cy * MM), (x1 * MM, cy * MM), width=.4)
            for y0, y1 in ((y - 9, y - 4), (y + h + 4, y + h + 9)):
                page.draw_line((x * MM, y0 * MM), (x * MM, y1 * MM), width=.4, dashes="[2 2]")
            page.insert_text((14 * MM, 14 * MM), f"Sheet {i + 1} of {n // 4}, {'back' if side else 'front'}. "
                             "Print on both sides, flip on the short edge. Dashes are the fold and staple line.", fontsize=7.5)
            ruler(page, 14, sh - 14, "")
    sheets.save(OUT / "manual-print-sheets.pdf", garbage=4, deflate=True)
    return n


# ---------------------------------------------------------------- box and tray
def box_lines():
    """Cut and fold lines of the box, and where each panel sits, on an 11 x 17 sheet."""
    w, h, d = BOX["w"], BOX["h"], BOX["d"]
    d2 = d - .5                             # the last side tucks inside, so it is a hair narrower
    x0 = (TABLOID[0] - (GLUE + 2 * w + d + d2)) / 2
    y0 = (TABLOID[1] - h) / 2
    back, left, front, right = x0 + GLUE, x0 + GLUE + w, x0 + GLUE + w + d, x0 + GLUE + 2 * w + d
    end = right + d2
    panels = dict(back=(back, y0, w, h), left=(left, y0, d, h), front=(front, y0, w, h), right=(right, y0, d2, h),
                  lid_top=(back, y0 - d, w, d), lid_bottom=(back, y0 + h, w, d))
    folds = [(x, y0, x, y0 + h) for x in (back, left, front, right)]
    cuts = [f"M{back} {y0}L{x0} {y0 + 6}V{y0 + h - 6}L{back} {y0 + h}", f"M{end} {y0}V{y0 + h}"]
    for top in (1, 0):
        e, s = (y0, -1) if top else (y0 + h, 1)
        a, b, r = back + .5, left - .5, 5
        lid, tuck = e + s * d, e + s * (d + LID_TUCK)
        cuts.append(f"M{back} {e}H{a}V{lid}L{a + .7} {lid + s}V{tuck - s * r}Q{a + .7} {tuck} {a + .7 + r} {tuck}"
                    f"H{b - .7 - r}Q{b - .7} {tuck} {b - .7} {tuck - s * r}V{lid + s}L{b} {lid}V{e}H{left}")
        folds += [(a, e, b, e), (a, lid, b, lid)]
        for x, dx in ((left, d), (right, d2)):
            cuts.append(f"M{x} {e}L{x + 1} {e + s * 3}L{x + 3} {e + s * FLAP}H{x + dx - 3}L{x + dx - 1} {e + s * 3}L{x + dx} {e}")
            folds.append((x, e, x + dx, e))
        cuts.append(f"M{front} {e}H{right}")
    return cuts, folds, panels


def tray_lines():
    """A platform the cartridge drops through, and the sling that holds it."""
    s, wall, tab = BOX["w"] - 3, BOX["d"] - 4, 11
    cw, ch, ct = CART["w"] + 1, CART["h"] + 1, CART["t"] + .5
    x0, y0 = 20 + wall, (TABLOID[1] - s) / 2
    x1, y1 = x0 + s, y0 + s
    cuts, folds = [], [(x0, y0, x1, y0), (x0, y1, x1, y1), (x0, y0, x0, y1), (x1, y0, x1, y1)]
    for y, d in ((y0, -1), (y1, 1)):        # top and bottom walls, with corner tabs
        cuts.append(f"M{x0} {y}L{x0 - tab} {y + d * 2}V{y + d * (wall - 2)}L{x0} {y + d * wall}H{x1}"
                    f"L{x1 + tab} {y + d * (wall - 2)}V{y + d * 2}L{x1} {y}")
        folds += [(x0, y, x0, y + d * wall), (x1, y, x1, y + d * wall)]
    cuts += [f"M{x0} {y0}H{x0 - wall}V{y1}H{x0}", f"M{x1} {y0}H{x1 + wall}V{y1}H{x1}"]
    wx, wy = x0 + (s - cw) / 2, y0 + (s - ch) / 2
    cuts.append(f"M{wx} {wy}V{wy + ch}M{wx + cw} {wy}V{wy + ch}M{wx} {wy + ct}H{wx + cw}M{wx} {wy + ch - ct}H{wx + cw}")
    folds += [(wx, wy, wx + cw, wy), (wx, wy + ch, wx + cw, wy + ch)]
    sx, sy, glue = x1 + wall + 14, y0, 10
    total = 2 * glue + 2 * ct + cw
    sh = ch - 1
    cuts.append(f"M{sx} {sy}h{total}v{sh}h-{total}z")
    at = sx
    for step in (glue, ct, cw, ct):
        at += step
        folds.append((at, sy, at, sy + sh))
    names = [(x0 + s / 2, y0 + 12, "TRAY"), (x0 + s / 2, y0 + s / 2, "CARTRIDGE"), (sx + total / 2, sy + sh / 2, "SLING"),
             (x0 - 5, y0 - 9, "glue"), (x1 + 5, y0 - 9, "glue"), (x0 - 5, y1 + 10, "glue"), (x1 + 5, y1 + 10, "glue"),
             (sx + 5, sy + sh / 2, "glue"), (sx + total - 5, sy + sh / 2, "glue")]
    return cuts, folds, names, (sx, sy + sh + 10)


def lines_svg(cuts, folds, extra=""):
    w, h = TABLOID
    f = "".join(f'<path d="M{a} {b}L{c} {d}"/>' for a, b, c, d in folds)
    c = "".join(f'<path d="{p}"/>' for p in cuts)
    return (f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:inkscape="http://www.inkscape.org/namespaces/inkscape" '
            f'width="{w}mm" height="{h}mm" viewBox="0 0 {w} {h}" style="position:absolute;left:0;top:0">{extra}'
            f'<g id="Folds" inkscape:label="Folds" inkscape:groupmode="layer" fill="none" stroke="#0078ff" stroke-width=".25" stroke-dasharray="2 1.2">{f}</g>'
            f'<g id="Cuts" inkscape:label="Cuts" inkscape:groupmode="layer" fill="none" stroke="#e0007a" stroke-width=".3">{c}</g></svg>')


def ticks(folds, cuts_box):
    """Short marks outside the artwork, so no line prints on the finished box."""
    x0, y0, x1, y1 = cuts_box
    xs = sorted({round(a, 2) for a, b, c, d in folds if a == c})
    ys = sorted({round(b, 2) for a, b, c, d in folds if b == d})
    path = "".join(f"M{x} {y0 - 7}v5M{x} {y1 + 2}v5" for x in xs) + "".join(f"M{x0 - 7} {y}h5M{x1 + 2} {y}h5" for y in ys)
    return f'<path d="{path}" fill="none" stroke="#000" stroke-width=".2"/>'


def box(balance, im):
    cuts, folds, panels = box_lines()
    text = 'font-family="Barlow, Arial, sans-serif" text-anchor="middle" fill="#486080"'
    size = f'{BOX["w"]} x {BOX["h"]} mm'
    names = dict(front=f"FRONT  {size}", back=f"BACK  {size}", left="SIDE", right="SIDE", lid_top="TOP LID", lid_bottom="BOTTOM LID")

    def words(layer):
        out = ""
        for key, (x, y, w, h) in panels.items():
            cx, cy = x + w / 2, y + h / 2
            turn = f' transform="rotate(90 {cx} {cy})"' if w < 30 else ""
            out += f'<text x="{cx}" y="{cy + 1.5}" font-size="4.5"{turn}>{names[key]}</text>'
        gx, gy = panels["back"][0] - GLUE / 2, panels["back"][1] + BOX["h"] / 2
        out += f'<text x="{gx}" y="{gy}" font-size="4" transform="rotate(-90 {gx} {gy})">GLUE</text>'
        return f'<g id="{layer}" inkscape:label="{layer}" inkscape:groupmode="layer" {text}>{out}</g>'

    safe = "".join(f'<rect x="{x + 4}" y="{y + 4}" width="{w - 8}" height="{h - 8}"/>' for x, y, w, h in panels.values())
    guides = (f'<g id="Safe_area" inkscape:label="Safe area" inkscape:groupmode="layer" fill="none" stroke="#30a060" stroke-width=".2">{safe}</g>'
              + words("Panel_names"))
    art_layer = '<g id="Your_art_here" inkscape:label="Your art here" inkscape:groupmode="layer"></g>'
    template = lines_svg(cuts, folds, art_layer + guides)
    (OUT / "box-template.svg").write_text(template)

    # Artwork: panels with bleed, clipped to the cut shape grown by the bleed.
    x0, x1 = panels["back"][0], panels["right"][0] + panels["right"][2]
    tall = BOX["h"] + 2 * (BOX["d"] + LID_TUCK)
    y0 = panels["back"][1] - BOX["d"] - LID_TUCK
    html = (ROOT / "print/box.html").read_text()
    x, y, w, h = panels["front"]
    panels["front"] = (x, y - BLEED, w, h + 2 * BLEED)
    html = re.sub(r'data-panel="(\w+)"', lambda m: 'style="position:absolute;overflow:hidden;left:{}mm;top:{}mm;width:{}mm;height:{}mm"'
                  .format(*panels[m[1]]), html)
    ink = "".join(f'<path d="{c}" fill="{NIGHT}" stroke="{NIGHT}" stroke-width="{2 * BLEED}" stroke-linejoin="round"/>' for c in cuts[2:])
    px, py, _, ph = panels["back"]
    ink += f'<rect x="{px - BLEED}" y="{py - BLEED}" width="{x1 - px + 2 * BLEED}" height="{ph + 2 * BLEED}" fill="{NIGHT}"/>'
    w, h = TABLOID
    under = f'<svg viewBox="0 0 {w} {h}" style="position:absolute;left:0;top:0;width:{w}mm;height:{h}mm">{ink}{ticks(folds, (x0 - GLUE, y0, x1, y0 + tall))}</svg>'
    note = ('<div style="position:absolute;left:16mm;top:9mm">Torque Rivals box, printed side. Trace the cut lines from page 2, '
            'and score every fold between the small marks before folding.</div>')
    note2 = '<div style="position:absolute;left:16mm;top:9mm">Pink: cut. Blue dashes: score and fold. Green: keep words and faces inside. Run art 3 mm past every cut.</div>'
    sheet = '<div style="position:relative;width:431.8mm;height:279.4mm;overflow:hidden;break-after:{}">{}</div>'.format
    tcuts, tfolds, tnames, (tx, ty) = tray_lines()
    tlabels = f'<g {text}>' + "".join(f'<text x="{x}" y="{y}" font-size="{3 if t == "glue" else 4.5}">{t}</text>' for x, y, t in tnames) + "</g>"
    steps = fill((ROOT / "print/assembly.html").read_text(), balance, im)
    body = (sheet("page", under + fill(html, balance, im) + note) + sheet("page", template + note2)
            + sheet("auto", lines_svg(tcuts, tfolds, tlabels) + f'<div style="position:absolute;left:{tx}mm;top:{ty}mm;width:{w - tx - 20}mm">{steps}</div>'))
    doc = pdf("box-and-tray", body, w, h)
    assert len(doc) == 3, f"box PDF has {len(doc)} pages, expected 3"
    for page in doc:
        ruler(page, 16, h - 9, "")
    doc.save(OUT / "box-and-tray.pdf", garbage=4, deflate=True)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    balance = json.loads((ROOT / "data/balance.json").read_text())
    load_tracks()
    im = images()
    n = manual(balance, im)
    box(balance, im)
    print(f"{n}-page manual, box and tray in {OUT.relative_to(ROOT)}/")


if __name__ == "__main__":
    main()
