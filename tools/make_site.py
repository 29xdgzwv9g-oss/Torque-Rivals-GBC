"""Put the web version together in build/site: the page in web/, the ROM and the brand art.

Run `make` first. To try it: python3 -m http.server -d build/site
It also writes build/torquerivals.html, the whole page in one file that opens with a double click.
"""
import base64
import json
import re
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SITE = ROOT / "build/site"


def tracks():
    """The course names, in the game's order."""
    text = "".join((ROOT / f"src/tracks_{f}.c").read_text() for f in "ab")
    names = [n for _, n in sorted(re.findall(r'\{ map(\d), "([A-Z ]+)"', text))]
    assert len(names) == 9, names
    return [n.title() for n in names]


def rivals():
    """The rivals' made-up scores, as web/boards.js reads them out of a new save."""
    boards = json.loads((ROOT / "data/balance.json").read_text())["boards"]
    out = []
    for b, key in enumerate(("time", "dares", "damage", "cred")):
        for name, *value, secs in boards[key]:
            time = round(secs * 10)
            out.append(dict(board=b, name=name, value=value[0] if value else time, time=time))
    for i, (name, secs) in enumerate(boards["laps"] + boards["laps_reversed"]):
        out.append(dict(board=4 + i, name=name, value=round(secs * 60), time=0))
    return out


def one_file():
    """The site with every file folded into index.html, for playing without a web server."""
    types = {".svg": "image/svg+xml", ".png": "image/png", ".woff2": "font/woff2", ".json": "application/json",
             ".wasm": "application/wasm", ".js": "text/javascript"}

    def data(name, text=None):
        raw = (SITE / name).read_bytes() if text is None else text.encode()
        return f"data:{types[Path(name).suffix]};base64,{base64.b64encode(raw).decode()}"

    def fold(text, pattern, make):
        text, n = re.subn(pattern, make, text)
        assert n, pattern
        return text

    # Modules inside data: addresses cannot use relative names, so they get plain ones.
    modules = {}
    for path in SITE.glob("*.js"):
        text = re.sub(r'from "\./(\w+)\.js"', r'from "\1"', path.read_text())
        if path.stem == "main":
            text = fold(text, r'fetch\("(\w+\.json)"\)', lambda m: f'fetch("{data(m[1])}")')
            text = fold(text, r"`binjgb/\$\{file\}`", lambda m: f'"{data("binjgb/binjgb.wasm")}"')
        modules[path.stem] = data(path.name, text)
    css = fold((SITE / "style.css").read_text(), r"url\((art/[^)]+)\)", lambda m: f"url({data(m[1])})")
    page = (SITE / "index.html").read_text()
    page = fold(page, r'<link rel="stylesheet" href="style.css">', lambda m: f"<style>{css}</style>")
    page = fold(page, r'(src|href)="(art/[^"]+)"', lambda m: f'{m[1]}="{data(m[2])}"')
    page = fold(page, r'href="binjgb/LICENSE.txt"', lambda m: 'href="https://github.com/binji/binjgb/blob/main/LICENSE"')
    page = fold(page, r'<script src="(binjgb/binjgb.js)"></script>', lambda m: f'<script src="{data(m[1])}"></script>')
    page = fold(page, r'<script type="module" src="main.js"></script>', lambda m:
                f'<script type="importmap">{json.dumps(dict(imports=modules))}</script>\n<script type="module">import "main";</script>')
    (ROOT / "build/torquerivals.html").write_text(page)


def main():
    shutil.rmtree(SITE, ignore_errors=True)
    shutil.copytree(ROOT / "web", SITE)
    # As text, because some hosts refuse to serve a .gbc file.
    rom = base64.b64encode((ROOT / "build/torquerivals.gbc").read_bytes()).decode()
    (SITE / "rom.json").write_text(json.dumps(dict(rom=rom)))
    art = SITE / "art"
    art.mkdir()
    for name in ("logo.svg", "tr-mark.svg"):
        shutil.copy(ROOT / "print/brand" / name, art)
    # Cut the city off at the ground: below it are pieces of the postcard's road.
    city = (ROOT / "print/brand/city.svg").read_text()
    assert 'viewBox="260 60 182 228"' in city
    (art / "city.svg").write_text(city.replace('viewBox="260 60 182 228"', 'viewBox="260 60 182 143.7"'))
    for name in ("josefin-sans-latin-700-normal", "barlow-latin-400-normal", "barlow-latin-600-normal"):
        shutil.copy(ROOT / f"print/fonts/{name}.woff2", art)
    for name in ("LICENSE", "LICENSE-josefin-sans"):
        shutil.copy(ROOT / "print/fonts" / name, art / f"{name}.txt")
    shutil.copy(ROOT / "res/title.png", art)
    (SITE / "game.json").write_text(json.dumps(dict(tracks=tracks(), rivals=rivals())))
    one_file()
    print(f"{SITE.relative_to(ROOT)}: {sum(f.stat().st_size for f in SITE.rglob('*') if f.is_file()) // 1024} KB")


if __name__ == "__main__":
    main()
