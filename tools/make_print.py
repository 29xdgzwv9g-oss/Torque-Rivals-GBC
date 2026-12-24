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
# Cover scenes, bleed included: width, height, logo width, logo top, horizon, scale of the city.
COVERS = dict(box=(125, 131, 97, 9, 109, .315), manual=(91, 101, 71, 11, 86, .25))
LETTER, TABLOID = (279.4, 215.9), (431.8, 279.4)

# Bard's brand colors, from the Illustrator files.
NIGHT, NAVY, SLATE, ICE, GOLD = "#0e222d", "#0e354e", "#355c71", "#a5c8d1", "#c89b44"
CYAN, SKY, CORAL = "#4fc5d5", "#244558", "#ff4840"


def car_colors():
    """Each car's three colors, read from car_colors in src/gfx.c so the print always matches the game."""
    code = (ROOT / "src/gfx.c").read_text()
    names = dict(re.findall(r"#define (\w+)\s+(RGB8\([\d, ]+\))", code))
    table = re.search(r"car_colors\[\]\[4\] = \{\n(.*?)\n\};", code, re.S)[1]
    table = re.sub(r"\b[A-Z]+\b", lambda m: names[m[0]], table)
    order = "vance sable volt razor jinx kage blitz zero enforcer brute stiletto".split()
    rows = [["#%02x%02x%02x" % tuple(map(int, c)) for c in re.findall(r"RGB8\((\d+),\s*(\d+),\s*(\d+)\)", line)]
            for line in table.splitlines()]
    assert len(rows) == len(order) and all(len(r) == 3 for r in rows), "car_colors in src/gfx.c has changed shape"
    return dict(zip(order, rows))


CARS = car_colors()
# Each car's row in res/cars.png.
CAR_ROW = dict(vance=0, kage=0, brute=1, razor=1, stiletto=2, sable=2, blitz=2, volt=3, jinx=3, enforcer=4, zero=5)
FACES = "vance", "sable", "zero", "hex", "razor", "jinx", "kage", "blitz"


# ---------------------------------------------------------------- game art
def art(name, box=None, clear=False, paint=None):
    """Art from res/ in its own colors, whole or cropped to box = (x, y, w, h).

    `clear` makes the first color of every set transparent, as on a sprite, and
    `paint` replaces the other three."""
    im = Image.open(ROOT / f"res/{name}.png")
    if box:
        x, y, w, h = box
        im = im.crop((x, y, x + w, y + h))
    out = im.convert("RGBA")
    if clear or paint:
        colors = [ImageColor.getrgb(c) + (255,) for c in paint or ()]
        out.putdata([(0, 0, 0, 0) if n % 4 == 0 else colors[n % 4 - 1] if paint else rgba
                     for n, rgba in zip(im.tobytes(), out.get_flattened_data())])
    return out


def tile(n):
    return art("tracktiles", (n * 16, 0, 16, 16))


def car(who, turn=4):
    """turn 0 faces up, 4 faces right."""
    return art("cars", (turn * 16, CAR_ROW[who] * 16, 16, 16), paint=CARS[who])


def data_uri(im, scale=8):
    buf = io.BytesIO()
    im.resize((im.width * scale, im.height * scale), Image.NEAREST).save(buf, "PNG")
    return "data:image/png;base64," + base64.b64encode(buf.getvalue()).decode()


def brand_svg(name):
    """The drawing inside one of the files in print/brand, and its viewBox."""
    text = (ROOT / f"print/brand/{name}.svg").read_text()
    return re.search(r"<svg[^>]*>(.*)</svg>", text, re.S)[1], [float(v) for v in re.search(r'viewBox="(.*?)"', text)[1].split()]


def logo(x, y, w, color=CYAN, name="logo"):
    """Bard's logo as a nested drawing, w wide, and how tall that makes it."""
    body, (x0, y0, w0, h0) = brand_svg(name)
    h = w * h0 / w0
    return f'<svg x="{x}" y="{y}" width="{w}" height="{h}" viewBox="{x0} {y0} {w0} {h0}" fill="{color}">{body}</svg>', h


def deco(w, h, logo_w, logo_y, horizon, scale):
    """Bard's postcard scene, rearranged for a cover w x h mm: sky rays, city, road and logo.

    The postcard's vanishing point (351.4, 204) lands in the middle, on the horizon."""
    vx, vy = 351.4, 204
    x0, y0, vw, vh = vx - w / 2 / scale, vy - horizon / scale, w / scale, h / scale
    # Rays: where the postcard's rays on the right meet a line 81 units out, mirrored to the left.
    rays = [(-10.5, -204, 13.4, -204), (40.8, -204, 68.2, -204), (80.6, -158.2, 80.6, -112.9),
            (80.6, -77.5, 80.6, -52.4), (80.6, -28.8, 80.6, -9.3)]
    rays += [(-a, b, -c, d) for a, b, c, d in rays[1:]]
    sky = "".join(f"M{vx} {vy}l{a * 9} {b * 9}L{vx + c * 9} {vy + d * 9}z" for a, b, c, d in rays)
    # The road and its gold edges, carried on past the edge of the postcard.
    body, _ = brand_svg("city")
    city, dashes = re.findall(r"(<g .*?</g>)", body, re.S)
    glow = base64.b64encode((ROOT / "print/brand/gate-glow.png").read_bytes()).decode()
    mark, _ = logo((w - logo_w) / 2, logo_y, logo_w)
    return f'''<svg viewBox="0 0 {w} {h}" style="display:block;width:{w}mm;height:{h}mm">
<svg width="{w}" height="{h}" viewBox="{x0} {y0} {vw} {vh}">
<rect x="{x0}" y="{y0}" width="{vw}" height="{vh}" fill="{SKY}"/><path d="{sky}" fill="{SLATE}"/>
<rect x="{x0}" y="{vy}" width="{vw}" height="{vh}" fill="{NAVY}"/>
<path d="M346 204H357.6L624 400H-698z" fill="{NIGHT}"/>
<path d="M343.4 204.2L-343.4 312.8V333.6L344.7 204.2zM359.7 204.4L623 402.6V439L358 204.4z" fill="{GOLD}"/>
<clipPath id="ground"><path d="M{x0} {y0}h{vw}V204.3H{x0}z"/></clipPath><g clip-path="url(#ground)">{city}</g><image x="308.16" y="128.64" width="88.08" height="118.8" href="data:image/png;base64,{glow}"/>{dashes}</svg>{mark}</svg>'''


def skirt(w, h):
    """Bard's table skirt for the narrow panels: chevrons run from both ends right up to the logo."""
    k = h / 2088
    one = lambda x: f"M{x} 0H{x + 530}L{x + 1143} 1044L{x + 530} 2088H{x}L{x + 613} 1044z"
    mark, lh = logo(0, 0, h * 1.25)
    tip = (w - h * 1.25) / 2 / k - 150  # the skirt leaves this gap before the logo, and 1000 between chevrons
    path = "".join(one(tip - 1143 - 1000 * i) for i in range(int(tip // 1000) + 2))
    mark, _ = logo((w - h * 1.25) / 2, (h - lh) / 2, h * 1.25)
    return (f'<svg viewBox="0 0 {w} {h}" style="display:block;width:{w}mm;height:{h}mm"><rect width="{w}" height="{h}" fill="{NIGHT}"/>'
            f'<g fill="{CYAN}"><path transform="scale({k})" d="{path}"/><path transform="translate({w}) scale({-k} {k})" d="{path}"/></g>{mark}</svg>')


TRACKS = []


def load_tracks():
    src = "".join((ROOT / f"src/tracks_{n}.c").read_text() for n in "ab")
    maps = ["".join(re.findall(r'"(.*?)"', m)) for m in re.findall(r"map\d\[\] =\n(.*?);", src, re.S)]
    for m, name, w in re.findall(r'\{ map(\d), "(.*?)", (\d+),', src):
        TRACKS.append((name, maps[int(m)], int(w)))


def track_map(i):
    """The course as a small picture, cropped to the road."""
    _, cells, w = TRACKS[i]
    color = {"P": "#ffd880", "=": CYAN, "~": "#78b048", "!": CORAL, "+": "#0090ff", "_": NIGHT, "%": ICE}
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
        while "DARES" not in g.text(0):
            g.press("a")
        snap(g, "dare")
        g.press("a")
        for _ in range(200):
            if g.sym("hud_split"):
                break
            g.tick(1)
        g.tick(135)
        g.pb.button_press("a")
        for k in range(12):                 # gas held, a shot every other beat
            g.tick(35)
            if k % 2:
                g.pb.button_press("b")
            g.tick(3)
            if g.hud().startswith("L1/3 3RD"):  # what page 7 explains, and no message over it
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
    for who in FACES:
        im["p_" + who] = art("portraits/" + who)
    for who in CARS:
        im["c_" + who] = car(who)
    im.update(t_boost=tile(1), t_sludge=tile(2), t_hazard=tile(3), t_pit=tile(7), t_crate=tile(6))
    im["t_crate"].alpha_composite(art("sprites", (56, 0, 8, 16), clear=True), (4, 0))
    return im


# ---------------------------------------------------------------- page building
def heading(text, color, mm):
    """A heading whose capitals are `mm` tall."""
    return f'<div class="head" style="color:{color};font-size:{mm / .7:.2f}mm">{text}</div>'


def controls():
    def label(x, y, text, what, anchor="start"):
        return (f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-size="2.5" font-weight="700">{text}</text>'
                f'<text x="{x}" y="{y + 2.9}" text-anchor="{anchor}" font-size="2.4">{what}</text>')
    line = '<path d="{}" fill="none" stroke="#355c71" stroke-width=".25"/>'.format
    return f'''<svg viewBox="0 0 75 39" style="width:75mm;height:39mm" font-family="Barlow" fill="{NIGHT}">
<path d="M17 1h41v31q0 6-6 6H23q-6 0-6-6z" fill="{NAVY}"/>
<path d="M25.2 9h4.6v4.7h4.7v4.6h-4.7V23h-4.6v-4.7h-4.7v-4.6h4.7z" fill="{ICE}"/>
<circle cx="52" cy="13" r="3" fill="{GOLD}"/><circle cx="44.4" cy="17" r="3" fill="{GOLD}"/>
<text x="52" y="14.1" text-anchor="middle" font-size="3.2" font-weight="700">A</text>
<text x="44.4" y="18.1" text-anchor="middle" font-size="3.2" font-weight="700">B</text>
<rect x="29.5" y="29" width="6" height="2" rx="1" fill="{ICE}"/><rect x="38.5" y="29" width="6" height="2" rx="1" fill="{ICE}"/>
{line("M27.5 10.5V5H15")}{line("M22 16H15")}{line("M27.5 21.5V26H15")}{line("M55 13H60")}{line("M44.4 20V24H60")}{line("M32.5 31V34.5H15")}{line("M41.5 31V34.5H60")}
{label(14, 4.6, "Up", "Turbo", "end")}{label(14, 15, "Left, Right", "Steer", "end")}{label(14, 25, "Down", "Drop trap", "end")}{label(14, 33.6, "Select", "Give up", "end")}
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
            + "".join(f'<rect x="{i * 5}" width="4.3" height="3" fill="{SLATE if i < st[k] else "#dbe6ea"}"/>' for i in range(5))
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
        if kind == "head":
            text, color, mm = rest.split("|")
            return heading(text, color, float(mm))
        if kind == "deco":
            return deco(*COVERS[rest])
        if kind == "skirt":
            return skirt(*map(float, rest.split("|")))
        if kind in ("img", "map"):
            name, mm = rest.split("|")
            pic = track_map(int(name)) if kind == "map" else im[name]
            return f'<img alt="" src="{data_uri(pic)}" style="width:{mm}mm;margin-inline:auto">'
        value = balance
        for part in tag.split("."):
            value = value[part]                 # a KeyError here means balance.json renamed something
        return str(value)
    html = re.sub(r"<!--.*?-->", "", html, flags=re.S)
    chevrons = "".join(f"M{x} 0h1.1l1 1l-1 1h-1.1l1-1z" for x in range(0, 93, 3))
    html = html.replace("</header>", f'<svg viewBox="0 0 91 2" style="width:91mm;height:2mm"><path d="{chevrons}" fill="{GOLD}"/></svg></header>')
    return re.sub(r"\{\{(.*?)\}\}", one, html)


def pdf(name, body, w, h):
    css = (ROOT / "print/print.css").read_text().replace("PRINT", (ROOT / "print").as_uri())
    page = OUT / f"{name}.html"
    page.write_text(f'<!doctype html><meta charset="utf-8"><title>{name}</title><style>{css}'
                    f'@page{{size:{w}mm {h}mm;margin:0}}</style>{body}'.replace("PRINT/", (ROOT / "print").as_uri() + "/"))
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
    balance["pay"]["act3"] = 2 * balance["pay"]["act"]
    load_tracks()
    im = images()
    n = manual(balance, im)
    box(balance, im)
    print(f"{n}-page manual, box and tray in {OUT.relative_to(ROOT)}/")


if __name__ == "__main__":
    main()
