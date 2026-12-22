#!/usr/bin/env python3
"""Set where a converted song loops, by editing its C file in src/songs/.

    python3 tools/set_loop.py src/songs/song_zero.c --end 873 --start 338

The song plays rows 0 to END-1, then repeats from row START (default 0).
Everything after END is removed. gbc-midi-converter always loops the whole song
and adds up to three rows of silence, which is heard as a stumble, so run this
again after converting a race song. Find END from the length of the music:
seconds * 59.73 / ticks per row.
"""
import argparse
import re
from pathlib import Path

ROWS = 64
CELL = re.compile(r"DN\((\w+),(\d+),(0x[0-9A-Fa-f]{3})\)")
BREAK, JUMP, CUT = 0xD, 0xB, 0xE


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("song", type=Path)
    ap.add_argument("--end", type=int, required=True)
    ap.add_argument("--start", type=int, default=0)
    args = ap.parse_args()
    text = args.song.read_text()

    orders = [re.search(r"order%d\[\] = \{(.*?)\};" % ch, text)[1].split(",") for ch in range(1, 5)]
    count = (args.end - 1) // ROWS + 1
    if not 0 <= args.start < args.end <= len(orders[0]) * ROWS:
        raise SystemExit("the loop must lie inside the song")

    def cells(name):
        body = re.search(r"unsigned char %s\[\] = \{\n(.*?)\n\};" % name, text, re.S)[1]
        return [CELL.search(line).groups() for line in body.splitlines()]

    def store(name, rows):
        nonlocal text
        body = "\n".join("    DN(%s,%s,%s)," % row for row in rows)
        text = re.sub(r"(unsigned char %s\[\] = \{\n).*?(\n\};)" % name,
                      lambda m: m[1] + body + m[2], text, count=1, flags=re.S)

    # Only the last pattern of each music voice changes; it must not be shared.
    last = (args.end - 1) % ROWS
    effects = {0: (BREAK, args.start % ROWS + 1)}
    if args.start:
        effects[2] = (JUMP, args.start // ROWS + 1)
    # A voice with no note on the first row would hold its last note across the
    # loop, so cut it on the last tick. The other music voice carries the loop
    # command. A two-command loop (--start) has no room left for a cut.
    ticks = int(re.search(r"const hUGESong_t \w+ = \{(\d+)", text)[1])
    first = [cells(orders[ch][args.start // ROWS])[args.start % ROWS] for ch in (0, 2)]
    if len(effects) == 1 and first[0][0] == "___":
        effects = {0: (CUT, ticks - 1), 2: effects[0]}
    elif len(effects) == 1 and first[1][0] == "___":
        effects[2] = (CUT, ticks - 1)
    for ch in (0, 2):
        name = orders[ch][count - 1]
        if sum(order.count(name) for order in (o[:count] for o in orders)) != 1:
            raise SystemExit("%s is shared, so it cannot hold the loop" % name)
        rows = cells(name)
        rows = rows[:last + 1] + [("___", "0", "0x000")] * (len(rows) - last - 1)
        if ch in effects:
            note, instrument, _ = rows[last]
            rows[last] = (note, instrument, "0x%X%02X" % effects[ch])
        store(name, rows)

    for ch in range(4):
        text = re.sub(r"(order%d\[\] = \{).*?(\};)" % (ch + 1),
                      lambda m: m[1] + ",".join(orders[ch][:count]) + m[2], text)
    text = re.sub(r"order_cnt = \d+;", "order_cnt = %d;" % (count * 2), text)
    used = {name for order in orders for name in order[:count]}
    for name in {name for order in orders for name in order} - used:
        text = re.sub(r"static const unsigned char %s\[\] = \{\n.*?\n\};\n+" % name, "", text, flags=re.S)
    note = " * Loop set by tools/set_loop.py: rows %d-%d repeat.\n" % (args.start, args.end - 1)
    text = re.sub(r" \* Loop set by .*\n", "", text)
    text = text.replace(" * Requires hUGEDriver.", note + " * Requires hUGEDriver.", 1)
    args.song.write_text(text)
    print("%s: rows %d-%d repeat" % (args.song.name, args.start, args.end - 1))


if __name__ == "__main__":
    main()
