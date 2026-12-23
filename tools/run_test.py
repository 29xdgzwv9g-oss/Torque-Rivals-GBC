"""Plays whole seasons headless on an AUTOPILOT build, from title to ending.

    make clean && make EXTRA_CFLAGS=-DAUTOPILOT
    python3 tools/run_test.py [seed ...] [--plus1] [--dares=never|always]

The game drives itself. Menus are answered at random, so different seeds see
different garages, story choices and endings. --plus1 to --plus3 start in that level
of New Game + with a tuned car. Dares are taken at random unless --dares says otherwise.
"""
import random
import sys

from gbtest import *

NO_MOD = 255
RIVALS = ("ZER", "SAB", "BLI", "KAG", "RAZ", "JIN")
POLICY = next((a[8:] for a in sys.argv if a.startswith("--dares=")), "")
DARES = ["lead", "wrecks", "lucky", "slides", "safe", "nogun", "noturbo"]   # * = for a part


def shop(g, rnd):
    """Spend like a player: random shelf picks, tune-ups with the rest."""
    for _ in range(40):
        cred, rows = g.run("cred"), []
        for row, y in enumerate((2, 3, 4, 5, 7, 8, 9, 10)):
            tag = g.text(y)[17:].strip()
            if tag.isdigit() and int(tag) <= cred and (row < 3 or row > 3 or rnd.random() < 0.2):
                rows.append(y)
        full = NO_MOD not in g.mods()
        rows = [y for y in rows if y > 5 or not full]
        if not rows:
            break
        y = rnd.choice(rows)
        while g.mem[0, 0x9800 + y * 32] != 69:
            g.press("down")
        g.press("a")
    while g.mem[0, 0x9800 + 13 * 32] != 69:
        g.press("up")
    g.press("a")


def play(seed, plus):
    rnd = random.Random(seed)
    if plus:
        g = resume(race=0, plus=plus, track=[t | 128 for t in range(8)] + [3, 0x88], ride=seed % 4,
                   mods=[NITRO, TWIN, SCRAP], tune=[4, 3, 2, 3], cred=[200, 0])
    else:
        g = Game()
        g.tick(seed * 17)                       # the title screen seeds the season
        g.press("a")
    with g:
        frames, races, spent, wrecks, started, dares, duels = 0, [], [], 0, False, [], []
        while frames < 60 * 3600:
            if g.sym("hud_split"):
                index = g.run("race")
                bet, part = g.run("bet"), g.sym("dare_part")
                while g.sym("hud_split"):
                    g.tick(60)
                    frames += 60
                g.tick(20)
                races.append(f"{index + 1}:{g.sym('race_place')}")
                wrecks += g.sym("race_kills")
                if g.sym("race_duel"):
                    duels.append(f"{index + 1}{'+' if 'DUEL WON' in g.screen() else '-'}")
                spent.append(sum(g.mem[SYM["_run"] + RUN["tune"] + i] for i in range(4)))
                if bet > 3:                     # DARE_LEAD and up
                    won = "DARE WON" in g.text(14) or "WON:" in g.text(14)
                    dares.append(DARES[bet - 4] + ("*" if part != 255 else "") + "-+"[won])
                bad = [r for r in g.screen().split("\n") if any(ord(c) < 32 for c in r)]
                assert not bad, bad
            alive = g.mem[SYM["_save"] + SAVE["has_run"]]
            started |= bool(alive)
            if started and not alive:
                break
            if g.text(0).startswith("GARAGE"):
                shop(g, rnd)
                continue
            if g.text(0).startswith("ANY DARES"):
                g.press(*["down"] * {"never": 0, "always": rnd.randint(1, 2)}.get(POLICY, rnd.randrange(3)), "a")
                continue
            if rnd.random() < 0.35:
                g.press(rnd.choice(("down", "up", "right")))
            g.press("a")
            frames += 27
        else:
            raise AssertionError(f"seed {seed}: season never ended\n{g.screen()}")
        won = g.mem[SYM["_save"] + SAVE["won"]]
        print(f"seed {seed}{f' NG+{plus}' if plus else ''}: {'WON' if won else 'OUT'} after {len(races)} starts, "
              f"{frames / 3600:.0f} min, {wrecks} wrecks, hearts {g.run('hearts')}, "
              f"tune-ups {spent[-1]} (race 9: {next((s for r, s in zip(races, spent) if r[0] == '9'), '-')}), "
              f"mods {sum(m != NO_MOD for m in g.mods())}, cred {g.run('cred')}, score {g.run('score')}, race time {g.run('time') / 60:.0f}s, "
              f"dares won {g.run('dares')}, damage {g.run('damage')}, endings {g.mem[SYM['_save'] + SAVE['endings']]:04b}, "
              f"dares {' '.join(dares) or 'none'}, duels {' '.join(duels) or 'none'}, race:place {' '.join(races)}, "
              f"lap records {sum(g.lap(t, r)[0] not in RIVALS for t in range(9) for r in (0, 1))}", flush=True)


if __name__ == "__main__":
    level = next((int(a[6:] or 1) for a in sys.argv if a.startswith("--plus")), 0)
    for arg in [a for a in sys.argv[1:] if not a.startswith("--")] or ["1"]:
        play(int(arg), level)
