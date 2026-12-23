#!/usr/bin/env python3
"""Choose what a converted song plays and where it loops, in its C file.

    python3 tools/set_loop.py src/songs/song_zero.c --play 0-873 --start 338
    python3 tools/set_loop.py src/songs/song_race_grieg.c --play 0-346,138-207

--play lists the rows to play, in order; the last row of each part is not played.
--start is the row of the new song to repeat from (default 0), so an opening can
play once. gbc-midi-converter always loops the whole song and adds up to three
rows of silence, which is heard as a stumble, so run this again after converting
a song. Row = seconds * 59.73 / ticks per row. Rows are those in the file now, so
start from a fresh conversion, not from a file this tool has already changed.
"""
import argparse
import re
from pathlib import Path

ROWS = 64
CELL = re.compile(r"DN\((\w+),(\d+),0x([0-9A-Fa-f]{3})\)")
PATTERN = re.compile(r"static const unsigned char (P\d+)\[\] = \{\n(.*?)\n\};\n", re.S)
ORDER = r"order%d\[\] = \{(.*?)\};"
REST = "___"
JUMP, BREAK, CUT = 0xB00, 0xD00, 0xE00
EMPTY = (REST, 0, 0)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("song", type=Path)
    ap.add_argument("--play", required=True)
    ap.add_argument("--start", type=int, default=0)
    args = ap.parse_args()
    text = args.song.read_text()
    ticks = int(re.search(r"const hUGESong_t \w+ = \{(\d+)", text)[1])

    patterns = {name: [(n, int(i), int(e, 16)) for n, i, e in CELL.findall(body)]
                for name, body in PATTERN.findall(text)}
    source = [[cell for name in re.search(ORDER % ch, text)[1].split(",") for cell in patterns[name]]
              for ch in range(1, 5)]
    parts = [tuple(map(int, part.split("-"))) for part in args.play.split(",")]
    length = sum(b - a for a, b in parts)
    if any(not 0 <= a < b <= len(source[0]) for a, b in parts) or not 0 <= args.start < length:
        raise SystemExit("those rows are not in the song")

    # Drop the converter's own loop command; keep notes and note cuts.
    voices = [[(n, i, 0 if e & 0xF00 in (JUMP, BREAK) else e) for n, i, e in voice] for voice in source]
    # Where the song jumps, a voice with no new note would hold its old one.
    ends = [b for a, b in parts]
    nexts = [a for a, b in parts[1:]]
    row = args.start
    for a, b in parts:
        if row < b - a:
            nexts.append(a + row)
            break
        row -= b - a
    song = []
    for voice in voices:
        out = []
        for (a, b), after in zip(parts, nexts):
            out += voice[a:b]
            note, instrument, effect = out[-1]
            if voice[after][0] == REST and not effect:
                out[-1] = (note, instrument, CUT + ticks - 1)
        song.append(out)

    # The loop command works from any voice, so use the ones that rest in races.
    commands = {3: BREAK + args.start % ROWS + 1}
    if args.start:
        commands[1] = JUMP + args.start // ROWS + 1
    for ch, command in commands.items():
        note, instrument, _ = song[ch][-1]
        song[ch][-1] = (note, instrument, command)

    names, orders, blocks = {}, [], []
    for voice in song:
        voice += [EMPTY] * (-length % ROWS)
        order = []
        for at in range(0, len(voice), ROWS):
            pattern = tuple(voice[at:at + ROWS])
            if pattern not in names:
                names[pattern] = "P%d" % len(names)
                blocks.append("static const unsigned char %s[] = {\n%s\n};\n" % (
                    names[pattern], "\n".join("    DN(%s,%d,0x%03X)," % cell for cell in pattern)))
            order.append(names[pattern])
        orders.append(order)

    first = PATTERN.search(text).start()
    last = [m.end() for m in PATTERN.finditer(text)][-1]
    text = text[:first] + "\n".join(blocks) + text[last:]
    for ch, order in enumerate(orders, 1):
        text = re.sub(ORDER % ch, "order%d[] = {%s};" % (ch, ",".join(order)), text)
    text = re.sub(r"order_cnt = \d+;", "order_cnt = %d;" % (len(orders[0]) * 2), text)
    note = " * Loop set by tools/set_loop.py: --play %s --start %d\n" % (args.play, args.start)
    text = re.sub(r" \* Loop set by .*\n", "", text)
    text = text.replace(" * Requires hUGEDriver.", note + " * Requires hUGEDriver.", 1)
    args.song.write_text(text)
    print("%s: %d rows, repeats from row %d" % (args.song.name, length, args.start))


if __name__ == "__main__":
    main()
