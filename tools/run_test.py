"""Plays whole seasons headless on an AUTOPILOT build, from title to ending.

    make clean && make EXTRA_CFLAGS=-DAUTOPILOT
    python3 tools/run_test.py [seed ...] [--plus]

The game drives itself. Menus are answered at random, so different seeds see
different garages, story choices and endings. --plus starts in New Game +.
"""
import random
import sys

from gbtest import *


def play(seed, plus):
    rnd = random.Random(seed)
    if plus:
        g = resume(race=0, plus=1, track=[t | 128 for t in range(8)] + [3, 0x88], ride=seed % 4)
    else:
        g = Game()
        g.tick(seed * 17)                       # the title screen seeds the season
        g.press("a")
    with g:
        frames, races, wrecks, started = 0, [], 0, False
        while frames < 40 * 3600:
            if g.sym("hud_split"):
                index = g.run("race")
                while g.sym("hud_split"):
                    g.tick(60)
                    frames += 60
                g.tick(20)
                races.append(f"{index + 1}:{g.sym('race_place')}")
                wrecks += g.sym("race_kills")
                bad = [r for r in g.screen().split("\n") if any(ord(c) < 32 for c in r)]
                assert not bad, bad
            alive = g.mem[SYM["_save"] + SAVE["has_run"]]
            started |= bool(alive)
            if started and not alive:
                break
            if rnd.random() < 0.35:
                g.press(rnd.choice(("down", "up", "right")))
            g.press("a")
            frames += 27
        else:
            raise AssertionError(f"seed {seed}: season never ended\n{g.screen()}")
        won = g.mem[SYM["_save"] + SAVE["won"]]
        print(f"seed {seed}{' NG+' if plus else ''}: {'WON' if won else 'OUT'} after {len(races)} starts, "
              f"{frames / 3600:.0f} min, {wrecks} wrecks, hearts {g.run('hearts')}, "
              f"strikes {g.run('strikes')}, endings {g.mem[SYM['_save'] + SAVE['endings']]:04b}, "
              f"race:place {' '.join(races)}", flush=True)


if __name__ == "__main__":
    for arg in [a for a in sys.argv[1:] if a != "--plus"] or ["1"]:
        play(int(arg), "--plus" in sys.argv)
