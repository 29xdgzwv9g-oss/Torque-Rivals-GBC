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

name, secs = BALANCE["boards"]["laps"][0]
HOUSE_LAP = (name, round(secs * 60))
# Enough to top every board: 1 minute on the clock, 90 dares, 60,000 damage.
SEASON = dict(time=[16, 14, 0, 0], dares=90, damage=[96, 234], score=[96, 234])

CURSOR = 69             # UI_CURSOR
HEART, HEART_EMPTY = 79, 76     # UI_HEART, UI_HEART_EMPTY
W_RAIL = 5
WEAPONS = "blaster missile mines emp oil rail".split()
RIVAL_STATS = [BALANCE["rivals"][k] for k in "sable razor jinx kage blitz zero".split()]
ICON_WEAPON = 0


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
            g.tick(60)
        g.to_track()
        g.expect("1/10", 9)
        g.expect("TOP 3", 11)
        g.to_grid()
        g.expect("ACT 1", 0)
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
        g.expect("TOP 3", 1)


def loop():
    """Race > Results > (story) > Garage > next race; a lost race is run again."""
    with resume(race=1, cred=[10, 0]) as g:     # race 2 has no scene after it
        g.start_race()
        g.finish(2, 0)
        g.press("a")
        g.expect("GARAGE", 0)
        assert g.run("cred") == 10 + PAY["second"] and g.run("race") == 2
        g.expect("NEXT RACE", 12)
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
        g.to_grid()
        g.expect("TOP 2", 1)
        g.start_race()
        g.mem[SYM["_race_bounty"]] = 40
        g.finish(3, 2)
        g.expect("STRIKE!", 13)
        g.expect("TRY AGAIN", 15)
        assert g.run("cred") == PAY["third"] + 40  # you keep what you earned
        g.press("a")
        g.expect("RACE AGAIN", 12)
        leave(g)
        assert g.run("race") == 6 and g.run("retries") == 1
        g.to_grid()
        g.expect("STRIKES", 1)


def strikes():
    """The third missed goal ends the season; acts clear one, Zero clears all."""
    def marks(g, y):
        return [t == 71 for t in g.mem[0, 0x9800 + y * 32:0x9800 + y * 32 + 20]].count(True)
    for race, before, label, after in ((2, 2, "-1 STRIKE", 1), (5, 1, "-1 STRIKE", 0),
                                       (8, 2, "STRIKES WIPED", 0), (3, 2, "", 2), (2, 0, "", 0)):
        with resume(race=race, strikes=before) as g:
            g.to_grid()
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
    while g.mem[0, 0x9800 + 12 * 32] != CURSOR:
        g.press("up")
    g.press("a")
    if "YOU WON" in g.text(0):
        g.press("b")
    g.to_track()


def tunes(g):
    a = SYM["_run"] + RUN["tune"]
    return list(g.mem[a:a + 4])


def garage():
    """Cred buys parts; prices climb; you can swap, back out, or buy nothing."""
    full = [RICOCHET, NITRO, SPIKE]
    with resume(step=GARAGE, race=1, mods=full, cred=[244, 1]) as g:
        price = int(g.text(1)[17:])
        assert price == PRICE["common"]                     # the top row is always a common mod
        g.press("a")
        g.expect("TAKE OFF:", 6)
        g.press("b")
        assert g.mods() == full and g.run("cred") == 500
        g.press("a", "down", "a")
        mods = g.mods()
        left = 500 - price
        assert g.run("cred") == left and mods[0] == RICOCHET and mods[1] != NITRO
        g.expect("SOLD", 1)
        g.press("a")
        assert g.run("cred") == left            # sold means sold
        g.press("down", "down", "down")
        name = g.text(4)[3:14].strip()
        g.expect("REPLACES", 15)
        g.press("a", "b")
        g.expect("MY CAR", 0)
        assert name in g.text(1)
        g.expect("SHOTS BOUNCE", 14)                # one mod explained at a time
        g.press("down", "down")
        g.expect("RAM CARS", 14)
        g.press("b")
        cred = g.run("cred")
        tune, step = PRICE["tune"], PRICE["tune_step"]
        assert cred >= 2 * tune + step + PRICE["restock"]
        g.press("down", "a", "a")               # the second level costs more
        cred -= 2 * tune + step
        assert tunes(g) == [2, 0, 0, 0] and g.run("cred") == cred
        assert int(g.text(6)[17:]) == tune + 2 * step
        shelf = g.text(2)
        g.press("down", "down", "down", "down", "a")
        assert g.text(2) != shelf and "SOLD" not in g.screen() and g.run("cred") == cred - PRICE["restock"]
        leave(g)
    with resume(step=GARAGE, race=1, cred=[30, 0], tune=[6, 0, 0, 0]) as g:
        g.expect("MAX", 6)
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
        g.to_grid()
        g.expect("FINAL: ZERO", 0)
        g.expect("WON'T", 9)
        g.expect("SHOOT", 10)
    with resume(race=1, hearts=2) as g:
        g.to_grid()
        g.mem[0xFF68] = 7 * 8 + 6               # six face palettes leave the gold text alone
        assert g.mem[0xFF69] == 0x7F
        rival = g.mem[SYM["_race_rival"]:SYM["_race_rival"] + 3]
        for x, r in zip((0, 7, 14), rival):     # under each face: the gun, then the drop
            for y, side in ((9, "front"), (10, "rear")):
                weapon = WEAPONS.index(RIVAL_STATS[r][side])
                a = 0x9800 + y * 32 + x
                assert g.mem[1, a] & 8 and g.mem[0, a] == ICON_WEAPON + weapon
                assert list(g.mem[0, a + 1:a + 6]) == list(range(188 + weapon * 5, 193 + weapon * 5))
    for race in range(10):                      # hearts under Sable, wherever she stands
        with resume(race=race, hearts=4, twist=[1] * 10, bet=1) as g:
            g.to_grid()
            crew = race in (7, 8)
            rival = list(g.mem[SYM["_race_rival"]:SYM["_race_rival"] + 3])
            assert (0 not in rival) == crew
            if not crew:
                a = 0x9800 + 11 * 32 + 7 * rival.index(0)
                assert list(g.mem[0, a:a + 6]) == [HEART] * 4 + [HEART_EMPTY] * 2, race
                assert not g.text(12).strip()
            assert not g.text(16).strip()       # nothing touches the controls
            assert ("ZERO'S CREW: FASTER" in g.screen()) == crew
            assert ("SABLE: AT ZERO POINT" in g.screen()) == crew


def bets():
    """Beat Sable, wreck two cars, and Hex's job pay out only when earned."""
    with resume(race=1, hearts=1, bet=1) as g:
        g.to_grid()
        g.expect("BET: BEAT SABLE")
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
            g.to_grid()
            g.expect("GET VOLT")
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
            paid += PAY["act"] if place < 4 else 0      # race 4 opens act two
            assert g.run("cred") == 200 + paid + (pays[bet] if won else -DARE["lose"]), (bet, road, place)
            g.expect("DARE WON" if won else "DARE LOST", 14)
            assert not g.run("bet")             # settled even when the race is lost
            if not won and place < 4:           # and never lost without a reason
                assert re.match(r" (YOU (GOT|LOST|CAME|USED|FIRED) |STRIKE!)", g.text(13)), g.text(13)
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
            g.to_grid()
            g.press("a")
            assert "SLIDES" not in g.screen()
    # Offers: two rivals from this grid, two different dares, B goes back to the same ones.
    names = ["SABLE", "RAZOR", "JINX", "KAGE", "BLITZ"]
    seen = set()
    for seed in range(10):
        with resume(race=1 + seed % 8, cred=[0, 0], seed=[seed * 23 + 1, seed]) as g:
            g.to_grid()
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
            g.to_grid()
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
            g.expect("WON", 2)
            for _ in range(8):
                g.press("down")
            g.press("a")                        # new stock never takes your prize away
            assert g.run("cred") == 300 - PRICE["restock"]
            g.expect("WON", 2)
            g.press("up", "up", "up", "up", "up", "up", "up")
            g.press("a")
            g.expect("TAKE OFF:", 6)
            g.press("b")
            assert g.run("won") == part + 1
            g.press("a", "a")
            assert g.mods() == [part, NITRO, SPIKE] and g.run("cred") == 300 - PRICE["restock"]
            assert not g.run("won")
            g.expect("SOLD", 2)
            leave(g)
    # With a free slot it goes on the car at once, and stays there.
    with resume(race=1, cred=[200, 0], mods=[RICOCHET, 255, 255]) as g:
        g.start_race(dare=2)
        part = g.sym("dare_part")
        g.run("bet", lead)
        g.finish(1)
        assert g.mods() == [RICOCHET, part, 255] and not g.run("won")
        g.expect("WON:", 14)
        for _ in range(2):                      # through the garage and another race
            g.press("a")
            for _ in range(12):
                if "GARAGE" in g.text(0):
                    break
                g.press("a")
                g.tick(30)
            leave(g)
            assert g.mods()[:2] == [RICOCHET, part]
            g.start_race()
            g.finish(1)
    # With a full car, the garage will not let you drive off without choosing.
    for take in (0, 1):
        with Game(battery(step=GARAGE, race=2, mods=[RICOCHET, NITRO, SPIKE])) as g:
            g.mem[SYM["_save"] + SAVE["has_run"] + 1 + RUN["won"]] = LEECH + 1
            g.resume()
            g.expect("WON", 2)
            g.press("up", "a")
            g.expect("YOU WON THIS", 0)
            g.press("a" if take else "b")
            g.to_track()
            assert g.mods() == ([LEECH, NITRO, SPIKE] if take else [RICOCHET, NITRO, SPIKE])
            assert not g.run("won")


def endings():
    """Four endings, and she kisses you only if you earned it."""
    for hearts, prize, bit, label in ((5, 1, 0, "GOLDEN HOUR"), (4, 1, 1, "TAILLIGHTS"),
                                      (2, 1, 2, "CROWN OF ASH"), (6, 2, 3, "THE NEW ZERO")):
        with resume(race=9, hearts=hearts, prize=prize) as g:
            g.to_grid()
            g.expect("WIN!", 1)
            g.start_race()
            assert 5 in g.mem[SYM["_race_rival"]:SYM["_race_rival"] + 3]
            g.finish(1)
            g.expect("ZERO IS BEATEN", 15)
            g.press("a")
            g.expect(label, 14)                 # the picture, then its words
            assert [g.mem[0, 0x9800 + i] for i in range(20)] == list(range(16, 36))
            assert all(g.mem[1, 0x9800 + i] & 8 for i in range(20))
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
            g.to_track()
            g.expect("REVERSED", 6)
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
        assert g.mem[s + 4:s + 12] == [8, 15, 0, 10, 5, 0, 1, 1]
        assert g.lap(0) == HOUSE_LAP and not g.mem[s + SAVE["has_run"]]
        assert bytes(g.mem[0, 0xA100:0xA140]) == bytes(v3)      # untouched
    v4 = bytearray(98)                          # the first public version
    v4[:12] = b"TRQ1" + bytes([4, 15, 5, 7, 2, 1, 1, 1])
    v4[12:14] = bytes([15, 2])                  # 8.8 seconds: Vance's record now
    v4[48:52] = bytes([15, 39, 2, 1])
    v4[50:52] = bytes([2, 1])
    v4[-1] = checksum(v4[:-1])
    old[0x200:0x200 + 98] = v4
    with Game(old) as g:
        s = SYM["_save"]
        assert g.mem[s + 4:s + 12] == [8, 15, 5, 7, 2, 1, 1, 1] and g.lap(0) == ("VAN", 527)
        assert g.score(CRED, 0)[:2] == ("VAN", 9999)
        assert g.mem[s + SAVE["song"]] == 2 and not g.mem[s + SAVE["has_run"]]
    v1 = bytearray(55)
    v1[:12] = b"TRQ1" + bytes([1, 15, 7, 9, 2, 1, 1, 0])
    v1[-1] = checksum(v1[:-1])
    old = bytearray(8192)
    old[:55] = v1
    with Game(old) as g:
        assert g.mem[SYM["_save"] + 4:SYM["_save"] + 12] == [8, 7, 0, 9, 2, 1, 1, 0]
    new = battery(won=2, plus_unlocked=1, champ=dict(ride=STILETTO, cred=[44, 1]),
                 race=6, retries=7, hearts=4, cred=[99, 0], strikes=2)[SRAM:SRAM + SAVE_SIZE]
    run = SAVE["has_run"] + 1                   # the first garage version: no strikes yet
    for version, slot, size, strikes in ((5, 0x300, 45, 0), (6, 0x400, 46, 2), (7, 0x500, 47, 2)):
        # Then strikes, then a won part. Best laps and score sat before the run.
        data = new[:12] + bytes(38) + new[12:run + size] + new[run + RUN_SIZE:run + RUN_SIZE + size]
        data[4] = version
        data += bytes([checksum(data)])
        old[slot:slot + len(data)] = data
        with Game(old) as g:
            s = SYM["_save"]
            assert len(data) == 143 + 2 * (version - 5)
            assert g.mem[s + 4] == 8 and g.mem[s + SAVE["won"]] == 2
            assert g.mem[s + run + RUN_SIZE] == STILETTO
            assert bytes(g.mem[0, 0xA000 + slot:0xA000 + slot + len(data)]) == bytes(data)
            g.press("a")
            g.to_track()
            g.expect("7/10", 9)
            assert [g.run(k) for k in ("retries", "hearts", "cred", "strikes", "won")] == [7, 4, 99, strikes, 0]
            assert g.run("unranked") and not g.run("name") and not g.run("time")
    shelves = []
    for _ in range(2):
        with resume(step=GARAGE, race=3, place=1) as g:
            shelves.append([g.text(y) for y in (1, 2, 3)])
    assert shelves[0] == shelves[1]


def signed(g):
    a = SYM["_run"] + RUN["name"]
    return bytes(g.mem[a:a + 3])


def to_season(g):
    """From the last Results screen to the tally."""
    for _ in range(20):
        g.press("a")
        if "YOUR SEASON" in g.text(0):
            return
    raise AssertionError(g.screen())


def record(g, *keys, change=False):
    """On the new record screen: look, wait out the first half second, then press."""
    g.expect("UP/DOWN: LETTER" if change else "A:CONFIRM")
    g.press("a")                                # too soon to count
    g.tick(30)
    g.expect("UP/DOWN: LETTER" if change else "A:CONFIRM")
    g.press(*keys)


def leaderboards():
    """Every record gets its initials confirmed, ranks fairly, and outlives the save."""
    boards = BALANCE["boards"]
    with Game() as g:                           # a new cartridge has the rivals' scores
        for b, key in enumerate(("time", "dares", "damage", "cred")):
            for row, (name, *value, secs) in enumerate(boards[key]):
                assert g.score(b, row) == (name, *(value or [0]), round(secs * 10))
        assert g.lap(0) == HOUSE_LAP
        for _ in range(140):                    # left alone, the title shows them off
            g.tick(10)
            if "PRESS A BUTTON" in g.text(17):
                break
        g.expect("FASTEST SEASON", 0)
        g.press("b")
        g.expect("NEW GAME", 11)
    # The first record asks for initials; the next ones offer them back.
    with resume(race=1, name=[0] * 3) as g:
        g.to_track()
        g.expect("BEST", 13)
        g.start_race()
        g.finish(1, record=True)
        g.expect("LAP RECORD!", 7)
        g.press("a")
        g.expect("CONTAINER MAZE", 3)
        name, secs = boards["laps"][1]
        g.expect(f"BEATS {name} {secs}", 7)
        record(g, "up", "a", "down", "a", "left", "right", "b", "a", "a", change=True)     # B, -, A
        g.expect("GARAGE", 0)
        assert g.lap(1)[0] == "B-A" and signed(g) == b"B-A"
        leave(g)
        g.start_race()
        g.finish(1, record=True)
        track = g.mem[SYM["_run"] + RUN["track"] + 2]
        assert g.lap(track)[0] == "B-A"         # safe before you confirm
        g.press("a")
        record(g, "b", "up", "start")           # one letter on; this record only
        assert g.lap(1)[0] == "B-A" and g.lap(track)[0] == "C-A" and signed(g) == b"C-A"
        first = g.lap(track)
        ram = g.ram()
    with Game(ram) as g:                        # through a power cut
        assert g.lap(1)[0] == "B-A" and g.lap(track) == first
        g.press("a")
        assert signed(g) == b"C-A"
    with resume(race=1, track=[0x81] * 10, name=[0] * 3) as g:     # reversed is its own record
        g.start_race()
        forward = g.lap(1)
        g.finish(1, record=True)
        assert g.lap(1) == forward and g.lap(1, 1)[0] == "VAN"      # safe before you sign
        g.press("a")
        g.expect("REVERSED", 4)
        record(g, "start", change=True)
        assert g.lap(1, 1)[0] == "AAA"
        g.expect("GARAGE", 0)
    # The race clock, dares and damage add up, win or lose, and quitting counts too.
    with resume(race=1, cred=[200, 0], time=[100, 0, 0, 0], damage=[10, 0], dares=1) as g:
        g.start_race(go=False)
        g.sym("dare_part", 255)
        g.run("bet", 4)                         # finish first
        g.tick(135)
        g.put(SYM["_race_damage"], 300)
        g.finish(1)
        assert g.run("dares") == 2 and g.run("damage") == 310
        assert g.run("time") == 100 + g.word(SYM["_race_frames"]) > 200
        time = g.run("time")
        g.press("a")
        leave(g)
        g.start_race()
        g.press("start", "select", "down", "a")
        g.tick(30)
        assert g.run("time") == time + g.word(SYM["_race_frames"]) and g.run("dares") == 2
    # Armor you take off counts, and never more than the car had left.
    with resume(race=0) as g:
        g.start_race()
        for hp, damage in ((9, 2), (1, 1)):
            for i in range(2, 5):
                g.car(i, "state", OFF)
            x, y = g.gate(1)
            g.warp(0, x, y, angle=0)
            g.warp(1, x, y - 30, angle=0)
            g.car(1, "invuln", 0)
            g.car(1, "hp", hp)
            g.put(SYM["_race_damage"], 0)
            before = g.car(1, "hp")
            g.sym("race_lucky", 0)
            g.press("b")
            g.tick(10)
            dealt = g.word(SYM["_race_damage"])
            assert dealt == before - g.car(1, "hp") and (dealt == 1 if hp == 1 else dealt in (2, 4)), dealt
    # A whole season: every rank, letters typed once, and the order is right.
    with resume(race=9, name=[0] * 3, prize=1, **SEASON) as g:
        g.start_race()
        g.finish(1)
        to_season(g)
        assert g.screen().count("1ST PLACE!") == 4, g.screen()
        assert not g.mem[SYM["_save"] + SAVE["has_run"]]
        g.press("a")
        for title in ("FASTEST SEASON", "MOST DARES", "MOST DAMAGE", "MOST CRED"):
            g.expect(title, 3)
            record(g, "start", change=title == "FASTEST SEASON")
            g.expect(title, 0)
            g.expect("1ST AAA", 4)              # and there you are
            g.press("a")
        for b, key in enumerate(("time", "dares", "damage", "cred")):
            assert [g.score(b, row)[0] for row in range(5)] == ["AAA"] + [r[0] for r in boards[key][:4]]
        ram = g.ram()
    with Game(ram) as g:                        # erasing the save leaves the boards
        g.press("up", "a")
        g.expect("OPTIONS", 0)
        g.press("down", "down", "down", "a", "down", "a")
        g.expect("SAVE ERASED")
        assert not g.mem[SYM["_save"] + SAVE["won"]] and g.score(CRED, 0)[0] == "AAA"
        g.press("down", "a", "down", "a")       # and a reset brings the rivals back
        g.expect("BOARDS RESET")
        assert g.score(CRED, 0)[0] == boards["cred"][0][0] and g.lap(0) == HOUSE_LAP
    # A lost season has no time but keeps the rest; ties go to whoever was first.
    top = boards["dares"][0]
    for faster, place in ((-1, 0), (0, 1)):
        clock = round(top[2] * 60) + faster * 600
        with resume(race=0, strikes=2, dares=top[1], name=[0] * 3) as g:
            g.start_race()
            g.finish(4)
            a = SYM["_run"] + RUN["time"]
            g.mem[a:a + 4] = list(clock.to_bytes(4, "little"))
            to_season(g)
            assert "PLACE" not in g.text(4) and "BEAT ZERO" in g.text(15)
            assert g.score(DARES, place)[:2] == ("VAN", top[1])    # not signed yet
            assert g.score(TIME, 4)[0] == boards["time"][4][0]
    # New Game + and seasons from an older version play on, off the boards.
    for kw, label in ((dict(plus=1), "NG+"), ({}, "OLD SAVE")):
        with resume(race=9, prize=1, unranked=1, **SEASON, **kw) as g:
            g.start_race()
            g.finish(1)
            to_season(g)
            g.expect(label, 15)
            assert "PLACE!" not in g.screen() and g.score(CRED, 0)[0] == boards["cred"][0][0]
            g.press("a")
            g.expect("NEW GAME", 11)
    champ = dict(race=9, **SEASON)
    with Game(battery(won=1, plus_unlocked=1, champ=champ)) as g:
        g.mem[SYM["_save"] + SAVE["has_run"]] = 0
        g.press("up", "a", "a")
        assert g.run("unranked") == 1
        assert not (g.run("name") or g.run("time") or g.run("dares") or g.run("damage"))


def leaving():
    """SELECT on My Car goes to the title from anywhere, and nothing is lost."""
    def to_title(g, *keys):
        g.press(*keys)
        for _ in range(6):
            if "CONTINUE" in g.screen():
                return
            g.press("a")
            g.tick(40)
        g.expect("CONTINUE")
    for page in (0, 1):
        with resume(race=3, cred=[200, 0]) as g:
            g.to_grid() if page else g.to_track()
            g.press("b", "select")
            g.expect("LEAVING?", 0)
            g.press("a")                        # stay
            g.tick(50)
            g.expect("A:RACE!" if page else "A:NEXT", 17)
            g.press("b", "select", "down", "a")
            g.tick(20)
            g.expect("CONTINUE")
            g.press("a")
            g.start_race()
            assert g.run("race") == 3 and g.run("cred") == 200 and not g.run("strikes")
    with resume(step=GARAGE, race=1, cred=[244, 1]) as g:   # what you bought stays bought
        g.press("a")
        mods, cred, shelf = g.mods(), g.run("cred"), g.text(2)
        g.press("b", "select", "down", "a")
        g.tick(20)
        g.expect("CONTINUE")
        g.press("a")
        g.expect("GARAGE", 0)
        assert g.mods() == mods and g.run("cred") == cred and g.text(2) == shelf
        g.expect("SOLD", 1)
    with resume(race=3) as g:                   # leaving a race costs what giving up does
        g.start_race()
        g.press("start", "select", "a")
        g.tick(20)
        assert g.sym("hud_split")
        to_title(g, "start", "select", "down", "down", "a")
        g.press("a")
        g.expect("GARAGE", 0)
        assert g.run("strikes") == 1 and g.run("race") == 3
    with resume(race=3, strikes=2) as g:        # the last strike still ends the season
        g.start_race()
        g.press("start", "select", "down", "down", "a")
        g.tick(20)
        g.expect("STRIKE THREE", 13)
        g.press("a")
        g.expect("THREE STRIKES")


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
            clean(g)                            # the track
            g.to_grid()
            clean(g)
            g.press("b")
            clean(g)
            g.press("select")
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
            g.to_grid()
            g.press("a")
            for _ in range(3):
                clean(g)
                g.press("down")
    for won in (0, 1):
        with resume(race=9 if won else 0, strikes=2, name=[0] * 3, **SEASON) as g:
            g.start_race()
            g.finish(1 if won else 4)
            for _ in range(30):
                clean(g)
                if "NEW GAME" in g.text(11):
                    break
                g.press("a")
    with Game() as g:
        g.press("down", "down", "down", "a")
        for _ in range(4):
            clean(g)
            g.press("a")
        g.press("b", "down", "down", "down", "down", "a")
        for title in ("FASTEST SEASON", "DARES", "DAMAGE", "CRED", "LAPS", "REVERSED", "CAREER"):
            g.expect(title, 0)
            clean(g)
            g.press("right")


if __name__ == "__main__":
    main([new_game, loop, strikes, garage, levels, story, bets, dares, endings, plus, saves, leaderboards, leaving, menu_music, text_fits])
