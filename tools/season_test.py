"""Menus, garage, story, endings and saves on a normal build.

    python3 tools/season_test.py            all tests
    python3 tools/season_test.py garage     one test by name
"""
import io
import json
import re
import textwrap
from pathlib import Path

from gbtest import *

BALANCE = json.loads((Path(__file__).parents[1] / "data/balance.json").read_text())
PRICE, PAY, AI, CAR_DATA, DARE = (BALANCE[k] for k in ("price", "pay", "ai", "car", "dare"))

CURSOR = 69             # UI_CURSOR
HEART, HEART_EMPTY = 79, 76     # UI_HEART, UI_HEART_EMPTY
W_RAIL = 5


def new_game():
    """New Game to the first briefing, with a full season rolled."""
    with Game() as g:
        g.expect("NEW GAME", 11)
        g.press("down", "a")                    # New Game + is locked
        g.expect("NEW GAME", 11)
        g.press("up", "a")
        g.expect("PICK YOUR CAR", 0)
        g.press("left", "a")                    # Volt is locked
        g.expect("LOCKED")
        g.press("right", "right", "a")
        g.expect("STATIC", 1)
        g.press("a")
        while "SABLE" in g.text(1) or "STATIC" in g.text(1):
            g.press("a")
        g.expect("ACT 1", 0)
        g.expect("HARBOR LOOP", 3)
        assert g.run("ride") == BRUTE
        a = SYM["_run"] + RUN["track"]
        tracks, twists = list(g.mem[a:a + 10]), list(g.mem[a + 10:a + 20])
        assert sorted(tracks[:8]) == list(range(8)) and tracks[9] == 8
        assert set(tracks[:3]) == {0, 1, 2} and set(tracks[3:6]) == {3, 4, 5}
        assert tracks[8] & 0x80 and 1 <= tracks[8] & 0x7F <= 4
        assert twists[0] == twists[9] == CLEAR and all(1 <= t <= 5 for t in twists[1:9])
        assert all(x != y for x, y in zip(twists, twists[1:])) and PATROL not in twists[:3]
        g.press("b")
        g.expect("MISSILE", 1)
        g.press("b")
        g.expect("FINISH TOP 3", 6)


def loop():
    """Race > Results > (story) > Garage > next race; a lost race is run again."""
    with resume(race=1, cred=[10, 0]) as g:     # race 2 has no scene after it
        g.start_race()
        g.finish(2, 0)
        g.press("a")
        g.expect("GARAGE", 0)
        assert g.run("cred") == 10 + PAY["second"] and g.run("race") == 2
        g.expect("NEXT RACE", 13)
        leave(g)
        assert g.run("race") == 2 and not g.run("retries")
    with resume(race=0) as g:                   # race 1 has one
        g.start_race()
        g.finish(3)
        g.press("a")
        g.expect("SABLE", 1)
        choose(g, 2)
        g.press("a")
        g.expect("GARAGE", 0)
        assert g.run("race") == 1
    with resume(race=6, cred=[0, 0]) as g:      # act three wants the top two
        g.expect("FINISH TOP 2", 6)
        g.start_race()
        g.mem[SYM["_race_bounty"]] = 40
        g.finish(3, 2)
        g.expect("STRIKE!", 13)
        g.expect("TRY AGAIN", 15)
        assert g.run("cred") == PAY["third"] + 40  # you keep what you earned
        g.press("a")
        g.expect("RACE AGAIN", 13)
        leave(g)
        assert g.run("race") == 6 and g.run("retries") == 1
        g.expect("STRIKES", 1)


def strikes():
    """The third missed goal ends the season; acts clear one, Zero clears all."""
    def marks(g, y):
        return [t == 71 for t in g.mem[0, 0x9800 + y * 32 + 17:0x9800 + y * 32 + 20]].count(True)
    for race, before, label, after in ((2, 2, "-1 STRIKE", 1), (5, 1, "-1 STRIKE", 0),
                                       (8, 2, "STRIKES WIPED", 0), (3, 2, "", 2), (2, 0, "", 0)):
        with resume(race=race, strikes=before) as g:
            assert marks(g, 1) == before
            g.start_race()
            g.finish(1)
            assert g.run("strikes") == after, race
            if label:
                g.expect(label, 15)
            else:
                assert not g.text(15).strip()
    champ = dict(ride=BRUTE, front=W_RAIL, rear=2, tune=[4, 3, 2, 1], cred=[44, 1], race=9)
    with Game(battery(won=1, plus_unlocked=1, champ=champ, race=9, strikes=1, cred=[0, 0])) as g:
        g.press("a")
        g.start_race()
        g.finish(2)
        assert g.run("strikes") == 2 and marks(g, 13) == 2
        assert g.run("cred") == PAY["second"]      # a loss still pays
        g.press("a")
        g.expect("GARAGE", 0)
        leave(g)
        g.start_race()
        g.finish(4)
        g.expect("STRIKE THREE", 13)
        assert marks(g, 13) == 3
        g.press("a")
        g.expect("STATIC", 1)
        g.expect("THREE STRIKES")
        for _ in range(4):
            if "CONTINUE" in g.screen() or "NEW GAME" in g.text(11):
                break
            g.press("a")
        g.expect("NEW GAME", 11)
        s = SYM["_save"]
        assert not g.mem[s + SAVE["has_run"]] and g.mem[s + SAVE["won"]] == 1
        g.press("down", "a")                    # the last winning car is still there
        g.expect("KEEP YOUR CAR", 3)
        g.press("a")
        assert g.run("cred") == 300 and tunes(g) == [4, 3, 2, 1] and not g.run("strikes")


def leave(g):
    """Go up from the first shelf row to the last one, and out."""
    while g.mem[0, 0x9800 + 13 * 32] != CURSOR:
        g.press("up")
    g.press("a")
    g.expect("A:RACE!", 17)


def tunes(g):
    a = SYM["_run"] + RUN["tune"]
    return list(g.mem[a:a + 4])


def garage():
    """Cred buys parts; prices climb; you can swap, back out, or buy nothing."""
    full = [RICOCHET, NITRO, SPIKE]
    with resume(step=GARAGE, race=1, mods=full, cred=[244, 1]) as g:
        price = int(g.text(2)[17:])
        assert price == PRICE["common"]                     # the top row is always a common mod
        g.press("a")
        g.expect("TAKE OFF:", 6)
        g.press("b")
        assert g.mods() == full and g.run("cred") == 500
        g.press("a", "down", "a")
        mods = g.mods()
        left = 500 - price
        assert g.run("cred") == left and mods[0] == RICOCHET and mods[1] != NITRO
        g.expect("SOLD", 2)
        g.press("a")
        assert g.run("cred") == left            # sold means sold
        g.press("down", "down", "down")
        name = g.text(5)[3:14].strip()
        g.expect("REPLACES", 16)
        g.press("a", "b")
        g.expect("MY CAR", 0)
        assert name in g.text(1)
        g.expect("SHOTS BOUNCE", 15)                # one mod explained at a time
        g.press("down", "down")
        g.expect("RAM CARS", 15)
        g.press("b")
        cred = g.run("cred")
        tune, step = PRICE["tune"], PRICE["tune_step"]
        assert cred >= 2 * tune + step + PRICE["restock"]
        g.press("down", "a", "a")               # the second level costs more
        cred -= 2 * tune + step
        assert tunes(g) == [2, 0, 0, 0] and g.run("cred") == cred
        assert int(g.text(7)[17:]) == tune + 2 * step
        shelf = g.text(3)
        g.press("down", "down", "down", "down", "a")
        assert g.text(3) != shelf and "SOLD" not in g.screen() and g.run("cred") == cred - PRICE["restock"]
        leave(g)
    with resume(step=GARAGE, race=1, cred=[30, 0], tune=[6, 0, 0, 0]) as g:
        g.expect("MAX", 7)
        g.press("a", *["down"] * 4, "a", "down", "a")
        assert g.run("cred") == 30 and g.mods() == [255] * 3 and tunes(g) == [6, 0, 0, 0]


def levels():
    """Tune-ups change the car, and rivals level up race by race."""
    def stats(car, **kw):
        with resume(**kw) as g:
            g.start_race()
            return g.car(car, "base_top"), g.car(car, "hp_max"), g.car(car, "ammo_max")
    base, tuned = stats(0, race=0), stats(0, race=0, tune=[6, 6, 6, 6])
    assert [b - a for a, b in zip(base, tuned)] == [
        6 * CAR_DATA[k] for k in ("engine_step", "plating_step", "rack_step")]
    order = [stats(1, race=r) for r in (0, 3, 6)]   # car 1 is Sable until race 7
    assert order[0][0] < order[1][0] < order[2][0] and order[0][1] < order[1][1] < order[2][1]
    assert stats(1, race=0, plus=2)[0] == order[0][0] + 2 * AI["plus_speed"]


def choose(g, n):
    while "A:CHOOSE" not in g.text(17):
        g.press("a")
    g.press(*["down"] * n, "a")


def song_speed(g):
    """Ticks per row tells the songs apart: 6 is Sable's theme, 4 the story's, 3 the ending's."""
    return g.mem[SYM["_hUGE_mute_mask"] - 2]


def story():
    """Every scene, its effects, and a grayed-out choice you cannot afford."""
    for race, hearts, n, after, cred in (
            (0, 0, 0, 1, 450), (2, 1, 0, 3, 380), (2, 1, 1, 2, 500), (5, 4, 0, 6, 200),
            (5, 4, 2, 3, 700), (5, 1, 0, 2, 500), (6, 3, 2, 1, 750),
            (8, 4, 0, 4, 500), (8, 4, 1, 4, 1000)):
        with resume(step=STORY, race=race, hearts=hearts, cred=[244, 1]) as g:
            assert song_speed(g) == (6 if "SABLE" in g.text(1) else 4)
            choose(g, n)
            assert (g.run("hearts"), g.run("cred")) == (after, cred), (race, n)
            for _ in range(8):
                if "GARAGE" in g.text(0):
                    break
                told = "WON'T SHOOT" in g.screen().replace("\n", " ") or "SHOOT AT YOU" in g.screen()
                g.press("a")
            g.expect("GARAGE", 0)               # there is always time to spend it
            if hearts == 1 and after == 3:
                assert told                     # she says so when she becomes an ally
    with resume(step=STORY, race=0, cred=[20, 0]) as g:
        choose(g, 0)
        g.expect("A:CHOOSE", 17)
        assert g.run("cred") == 20
    # Her last line answers both her hearts and what you told Zero.
    for hearts, n, line in ((2, 0, "CLEAR MY"), (3, 0, "HOTWIRED"),
                            (2, 1, "CLEAR MY"), (3, 1, "WE'RE DONE")):
        with resume(step=STORY, race=8, hearts=hearts) as g:
            choose(g, n)
            g.press("a")
            g.expect(line)
    with resume(race=9, hearts=3) as g:
        g.expect("FINAL: ZERO", 0)
        g.expect("WON'T SHOOT")
    with resume(race=1, hearts=2) as g:
        g.expect("MISSILE+OIL")
    for race in range(10):                      # hearts always; the crew only in races 8 and 9
        with resume(race=race, hearts=4) as g:
            hearts = list(g.mem[0, 0x9800 + 2 * 32 + 14:0x9800 + 2 * 32 + 20])
            assert hearts == [HEART] * 4 + [HEART_EMPTY] * 2, race
            crew = race in (7, 8)
            assert ("ZERO'S CREW: FASTER" in g.text(7)) == crew
            assert ("SABLE: AT ZERO POINT" in g.text(11)) == crew


def bets():
    """Beat Sable, wreck two cars, and Hex's job pay out only when earned."""
    with resume(race=1, hearts=1, bet=1) as g:
        g.expect("BET: BEAT SABLE", 12)
        g.start_race()
        g.finish(1)
        g.expect("BET WON", 13)
        assert g.run("hearts") == 3 and not g.run("bet")
    with resume(race=1, hearts=1, bet=1) as g:
        g.start_race()
        g.finish(3)                             # Sable is car 1 and finished first
        g.expect("BET LOST", 13)
        assert g.run("hearts") == 1
    for kills, hearts in ((1, 2), (2, 4)):
        with resume(race=7, hearts=2, bet=2) as g:
            assert 0 not in g.mem[SYM["_race_rival"]:SYM["_race_rival"] + 3]
            g.start_race()
            g.finish(1, kills)
            assert g.run("hearts") == hearts
    for place, cars in ((3, 7), (2, 15)):
        with resume(race=4, bet=3) as g:
            g.expect("GET VOLT", 12)
            g.start_race()
            assert g.car(ENF, "state") == RACING
            g.finish(place)
            assert ("PICK IT IN NEW GAME" in g.text(14)) == (place == 2)
            assert g.mem[0, 0xA000 + SRAM + 5] == cars  # saved before you press A


def dares():
    """A rival's dare pays Cred or a part, costs Cred if you fail, and lasts one race."""
    lead, wrecks, lucky, slides, safe, no_gun, no_turbo = range(4, 11)
    pays = dict(zip(range(4, 11), (DARE["pay_" + k] for k in
                                   ("lead", "wrecks", "lucky", "slides", "safe", "no_gun", "no_turbo"))))
    # What happens on the road, the place, and whether each dare is won by it.
    cases = ((lead, {}, 1, 1), (lead, {}, 2, 0), (lead, dict(race_trailed=1), 1, 0),
             (wrecks, dict(race_kills=DARE["wreck_goal"]), 3, 1), (wrecks, dict(race_kills=1), 1, 0),
             (lucky, dict(race_lucky=DARE["lucky_goal"]), 4, 1), (slides, dict(race_slides=DARE["slide_goal"]), 2, 1),
             (slides, dict(race_slides=1), 1, 0), (safe, {}, 4, 1), (safe, dict(race_wrecked=1), 1, 0),
             (no_gun, {}, 1, 1), (no_gun, {}, 2, 0), (no_gun, dict(race_fired=1), 1, 0),
             (no_turbo, {}, 1, 1), (no_turbo, dict(race_turbo=1), 1, 0))
    for bet, road, place, won in cases:
        with resume(race=3, cred=[200, 0]) as g:
            g.start_race(go=False)              # say no, then plant the dare under test
            g.sym("dare_pay", pays[bet])
            g.sym("dare_part", 255)
            g.run("bet", bet)
            g.tick(135)
            for name, value in road.items():
                g.sym(name, value)
            kills = road.get("race_kills", 0)
            g.finish(place, kills)
            paid = [PAY["first"], PAY["second"], PAY["third"], 0][place - 1]
            assert g.run("cred") == 200 + paid + (pays[bet] if won else -DARE["lose"]), (bet, road, place)
            g.expect("DARE WON" if won else "DARE LOST", 14)
            assert not g.run("bet")             # settled even when the race is lost
    # The gun and the turbo button really are what breaks those two dares.
    with resume(race=3) as g:
        g.start_race()
        g.car(0, "boost", 64)
        assert not g.sym("race_fired") and not g.sym("race_turbo")
        g.press("down")
        assert not g.sym("race_fired")          # traps are allowed
        g.press("b", "up")
        assert g.sym("race_fired") and g.sym("race_turbo")
    # Leading a lap means crossing the line before every rival.
    for behind in (0, 1):
        with resume(race=3) as g:
            g.start_race()
            for i in range(1, 5):
                g.car(i, "state", OFF)
            count = g.sym("wp_count")
            g.car(1, "passed", count + behind)
            g.car(0, "passed", count)
            g.car(0, "next", 0)
            g.warp(0, *g.gate(0))
            g.tick(12)
            assert g.car(0, "passed") > count and g.sym("race_trailed") == behind
    # No linked slides where the corners are too far apart.
    for seed in range(8):
        with resume(race=3, track=[4] * 10, seed=[seed * 31 + 2, seed]) as g:
            g.press("a")
            assert "SLIDES" not in g.screen()
    # Offers: two rivals from this grid, two different dares, B goes back to the same ones.
    names = ["SABLE", "RAZOR", "JINX", "KAGE", "BLITZ"]
    seen = set()
    for seed in range(10):
        with resume(race=1 + seed % 8, cred=[0, 0], seed=[seed * 23 + 1, seed]) as g:
            grid = [names[i] for i in g.mem[SYM["_race_rival"]:SYM["_race_rival"] + 3]]
            g.press("a")
            g.expect("ANY DARES?", 0)           # an empty wallet still gets asked
            offer = [g.text(y) for y in (5, 6, 7, 9, 10, 11, 12)]
            assert offer[1] != offer[4] and offer[0] != offer[3]
            assert offer[0].split()[0] in grid and offer[3].split()[0] in grid
            seen |= {offer[1].strip(), offer[4].strip()}
            g.press("b", "a")
            assert [g.text(y) for y in (5, 6, 7, 9, 10, 11, 12)] == offer
    assert len(seen) >= 5, seen
    # The whole hint fits in its two rows.
    source = (Path(__file__).parents[1] / "src/shop.c").read_text()
    hints = re.findall(r'"([^"]+)"', source.split("dare_hints[] = {")[1].split("};")[0])
    assert len(hints) == 7 and all(len(textwrap.wrap(h, 18)) <= 2 for h in hints), hints
    # None on the first night, against Zero, or on top of a bet from the story.
    for kw in (dict(race=0), dict(race=9), dict(race=2, bet=1)):
        with resume(**kw) as g:
            g.press("a")
            assert "DARES" not in g.text(0) and not g.run("bet") > 3
    # A part: win it and it waits in the garage for free, through a power cut.
    for place in (1, 4):
        with resume(race=1, cred=[200, 0], mods=[RICOCHET, NITRO, SPIKE]) as g:
            g.start_race(dare=2)
            part, bet = g.sym("dare_part"), g.run("bet")
            assert part >= TWIN and bet > 3
            g.press("start")
            g.expect("DARE:", 14)
            g.press("start")
            g.run("bet", lead)
            g.finish(place)
            if place == 4:
                assert g.run("cred") == 200 - DARE["lose_part"] and not g.run("won")
                continue
            assert g.run("cred") == 200 + PAY["first"] and g.run("won") == part + 1
            g.expect("WON:", 14)
            ram = bytearray(g.mem[0, 0xA000:0xB000]) + bytearray(4096)
        with Game(ram) as g:
            g.press("a")
            g.expect("GARAGE", 0)
            g.expect("WON", 3)
            for _ in range(8):
                g.press("down")
            g.press("a")                        # new stock never takes your prize away
            assert g.run("cred") == 300 - PRICE["restock"]
            g.expect("WON", 3)
            g.press("up", "up", "up", "up", "up", "up", "up")
            g.press("a")
            g.expect("TAKE OFF:", 6)
            g.press("b")
            assert g.run("won") == part + 1
            g.press("a", "a")
            assert g.mods() == [part, NITRO, SPIKE] and g.run("cred") == 300 - PRICE["restock"]
            assert not g.run("won")
            g.expect("SOLD", 3)
            leave(g)


def endings():
    """Four endings, and she kisses you only if you earned it."""
    for hearts, prize, bit, label in ((5, 1, 0, None), (4, 1, 1, "TAILLIGHTS"),
                                      (2, 1, 2, "CROWN OF ASH"), (6, 2, 3, "THE NEW ZERO")):
        with resume(race=9, hearts=hearts, prize=prize) as g:
            g.expect("FINISH FIRST", 6)
            g.start_race()
            assert 5 in g.mem[SYM["_race_rival"]:SYM["_race_rival"] + 3]
            g.finish(1)
            g.expect("ZERO IS BEATEN", 15)
            g.press("a")
            if label:
                g.expect(label, 1)
            assert song_speed(g) == (6 if bit < 2 else 3)
            for _ in range(12):
                if "CHAMPION" in g.text(4):
                    break
                g.press("a")
            g.expect("CHAMPION", 4)
            g.expect("NEW GAME + OPEN", 15)
            g.expect("RETRIES", 13)
            g.press("a")
            assert ("STATIC" in g.text(1)) == (bit != 0)
            while "NEW GAME" not in g.text(11):
                g.press("a")
            s = SYM["_save"]
            assert g.mem[s + SAVE["endings"]] == 1 << bit
            assert g.mem[s + SAVE["won"]] == 1 and g.mem[s + SAVE["plus"]] == 1


def plus():
    """New Game + keeps the winning car, reverses the tracks and gets harder."""
    champ = dict(ride=BRUTE, front=W_RAIL, rear=2, mods=[TWIN, LEECH, 255], tune=[4, 3, 2, 1],
                 cred=[44, 1], race=9, hearts=6, retries=5, prize=1)
    for level, after in ((0, 1), (1, 2), (3, 3)):
        with Game(battery(won=1, plus_unlocked=1, champ=dict(champ, plus=level))) as g:
            g.mem[SYM["_save"] + SAVE["has_run"]] = 0
            g.press(*["up"] * 1, "a")
            g.expect("KEEP YOUR CAR", 3)
            g.expect(f"LEVEL {after} OF 3", 13)
            g.press("a")
            g.expect("HARBOR LOOP REVERSE", 3)
            assert (g.run("plus"), g.run("ride"), g.run("front"), g.run("cred")) == (after, BRUTE, W_RAIL, 300)
            assert g.mods() == [TWIN, LEECH, 255] and tunes(g) == [4, 3, 2, 1]
            assert not (g.run("race") or g.run("hearts") or g.run("retries") or g.run("prize"))
            a = SYM["_run"] + RUN["track"]
            assert [t >> 7 for t in g.mem[a:a + 10]] == [1] * 8 + [0, 1]
    with Game(battery(won=1, plus_unlocked=1)) as g:    # won before cars were kept
        g.press("up", "a")
        g.expect("START WITH 500", 3)
        g.press("a")
        g.expect("PICK YOUR CAR", 0)
    with resume(race=9, prize=1, tune=[1, 2, 3, 4], mods=[NITRO, 255, 255]) as g:
        g.start_race()
        g.finish(1)
        for _ in range(12):
            g.press("a")
            if "NEW GAME" in g.text(11):
                break
        g.press("down", "a")
        g.expect("KEEP YOUR CAR", 3)
        g.press("a")
        assert tunes(g) == [1, 2, 3, 4] and g.mods() == [NITRO, 255, 255]


def saves():
    """Older saves keep laps, counts and Hex's car; Continue is stable."""
    old = bytearray(8192)
    v3 = bytearray(64)
    v3[:12] = b"TRQ1" + bytes([3, 7, 3, 10, 5, 0, 1, 1])
    v3[12:14] = bytes([15, 5])
    v3[-1] = checksum(v3[:-1])
    old[0x100:0x140] = v3
    with Game(old) as g:
        s = SYM["_save"]
        assert g.mem[s + 4:s + 12] == [7, 15, 0, 10, 5, 0, 1, 1]
        assert g.word(s + 12) == 1295 and not g.mem[s + SAVE["has_run"]]
        assert bytes(g.mem[0, 0xA100:0xA140]) == bytes(v3)      # untouched
    v4 = bytearray(98)                          # the first public version
    v4[:12] = b"TRQ1" + bytes([4, 15, 5, 7, 2, 1, 1, 1])
    v4[12:14] = bytes([15, 5])
    v4[50:52] = bytes([2, 1])
    v4[-1] = checksum(v4[:-1])
    old[0x200:0x200 + 98] = v4
    with Game(old) as g:
        s = SYM["_save"]
        assert g.mem[s + 4:s + 12] == [7, 15, 5, 7, 2, 1, 1, 1] and g.word(s + 12) == 1295
        assert g.mem[s + 50] == 2 and not g.mem[s + SAVE["has_run"]]
    v1 = bytearray(55)
    v1[:12] = b"TRQ1" + bytes([1, 15, 7, 9, 2, 1, 1, 0])
    v1[-1] = checksum(v1[:-1])
    old = bytearray(8192)
    old[:55] = v1
    with Game(old) as g:
        assert g.mem[SYM["_save"] + 4:SYM["_save"] + 12] == [7, 7, 0, 9, 2, 1, 1, 0]
    new = battery(won=2, plus_unlocked=1, champ=dict(ride=STILETTO, cred=[44, 1]),
                 race=6, retries=7, hearts=4, cred=[99, 0], strikes=2)[SRAM:SRAM + SAVE_SIZE]
    run = SAVE["has_run"] + 1                   # the first garage version: no strikes yet
    for version, slot, lacks, strikes in ((5, 0x300, 2, 0), (6, 0x400, 1, 2)):
        size = RUN_SIZE - lacks                 # then strikes, but no won part
        data = new[:run + size] + new[run + RUN_SIZE:run + RUN_SIZE + size]
        data[4] = version
        data += bytes([checksum(data)])
        old[slot:slot + len(data)] = data
        with Game(old) as g:
            s = SYM["_save"]
            assert len(data) == 143 + 2 * (version - 5)
            assert g.mem[s + 4] == 7 and g.mem[s + SAVE["won"]] == 2
            assert g.mem[s + run + RUN_SIZE] == STILETTO
            assert bytes(g.mem[0, 0xA000 + slot:0xA000 + slot + len(data)]) == bytes(data)
            g.press("a")
            g.expect("RACE 7", 2)
            assert [g.run(k) for k in ("retries", "hearts", "cred", "strikes", "won")] == [7, 4, 99, strikes, 0]
    shelves = []
    for _ in range(2):
        with resume(step=GARAGE, race=3, place=1) as g:
            shelves.append([g.text(y) for y in (2, 3, 4)])
    assert shelves[0] == shelves[1]


def menu_music():
    """A menu sound borrows one music voice, then gives its note straight back."""
    with Game(battery(step=GARAGE, race=3), sound=True) as g:
        g.resume()
        duty, volume = 0xFF16, 0xFF17
        returned = 0
        for wait in range(40):
            g.tick(7 + wait % 5)
            held = g.mem[0xFF26] & 2 and g.mem[volume] == 0xF0
            g.pb.button_press("down" if wait % 2 else "up")
            g.tick(3)
            g.pb.button_release("down" if wait % 2 else "up")
            assert g.mem[duty] & 0xC0 == 0x80 and g.mem[volume] == 0xA1, "no menu sound"
            g.tick(6)
            returned += bool(held and g.mem[duty] & 0xC0 == 0x40 and g.mem[volume] == 0xF0)
        assert returned >= 30, returned


def text_fits():
    """No line on any briefing or menu runs off the 20-column screen."""
    def clean(g):
        for row in range(18):
            a = 0x9800 + row * 32
            assert not any(g.mem[0, a + 20:a + 32]), f"row {row} overflows\n{g.screen()}"
    for race in range(10):
        twist = [CLEAR] * 10
        twist[race] = race % 6
        with resume(race=race, hearts=3, bet=1 + race % 3, twist=twist, strikes=2,
                    mods=[race, race + 3, race + 6], tune=[6, 6, 6, 6]) as g:
            clean(g)
            g.press("b")
            clean(g)
    for race, place, bet in ((2, 1, 1), (2, 4, 0), (7, 1, 2), (4, 1, 3), (9, 1, 0)):
        with resume(race=race, bet=bet, strikes=1, twist=[CLEAR, RAIN, BOUNTY, RAIN, BOUNTY] * 2) as g:
            g.start_race()
            g.mem[SYM["_race_bounty"]] = 200
            g.sym("race_lucky", 9)
            g.finish(place, 2)
            clean(g)
    for seed in range(12):
        with resume(step=GARAGE, race=3, place=1 + seed % 2, seed=[seed * 9 + 1, seed],
                    mods=[[255] * 3, [seed % 16, 255, 255]][seed & 1]) as g:
            for _ in range(10):
                clean(g)
                g.press("down")
    for seed in range(16):
        with resume(race=1 + seed % 8, cred=[15, 39], seed=[seed * 13 + 1, seed]) as g:
            g.press("a")
            for _ in range(3):
                clean(g)
                g.press("down")
    with Game() as g:
        g.press("down", "down", "down", "a")
        for _ in range(4):
            clean(g)
            g.press("a")
        g.press("b", "down", "down", "down", "down", "a")
        g.expect("RECORDS", 0)
        clean(g)


if __name__ == "__main__":
    main([new_game, loop, strikes, garage, levels, story, bets, dares, endings, plus, saves, menu_music, text_fits])
