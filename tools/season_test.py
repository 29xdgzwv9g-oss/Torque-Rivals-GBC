"""Menus, garage, story, endings and saves on a normal build.

    python3 tools/season_test.py            all tests
    python3 tools/season_test.py garage     one test by name
"""
import io

from gbtest import *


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
        g.expect("MISSILE", 2)
        g.press("b")
        g.expect("GOAL: FINISH TOP 3", 6)


def one_choice():
    """Race > Results > Garage > (story) > next race, nothing else in between."""
    with resume(race=1) as g:                   # race 2 has no scene after it
        g.start_race()
        g.finish(2)
        g.press("a")
        g.expect("PICK 1 PART", 0)
        g.press("a")
        g.tick(60)
        g.expect("GOAL:")
        assert g.run("race") == 2 and not g.run("strikes")
    with resume(race=0) as g:                   # race 1 has one
        g.start_race()
        g.finish(3)
        g.press("a")
        g.expect("PICK 1 PART", 0)
        g.press("b")
        g.expect("SABLE", 1)


def garage():
    """You can always say no: skip, back out of a swap, restock."""
    full = [RICOCHET, NITRO, SPIKE]
    with resume(step=GARAGE, race=1, place=1, mods=full, cred=[120, 0]) as g:
        g.expect("RARE PART", 1)
        g.expect("SLOTS FULL", 10)
        g.press("a")
        g.expect("TAKE OFF:", 6)
        g.press("down", "b")
        assert g.mods() == full
        g.expect("SKIP", 17)
        shelf = [g.text(y) for y in (2, 3, 4)]
        g.press("select")
        assert g.run("cred") == 70 and [g.text(y) for y in (2, 3, 4)] != shelf
        g.press("select")                       # the second restock costs 100
        assert g.run("cred") == 70
        state = io.BytesIO()
        g.pb.save_state(state)
        g.press("b")
        assert g.mods() == full and g.run("cred") == 110
        g.expect("GOAL:")
        state.seek(0)
        g.pb.load_state(state)
        g.press("a", "down", "a")
        g.tick(60)
        mods = g.mods()
        assert mods[0] == RICOCHET and mods[2] == SPIKE and mods[1] >= TWIN
    with resume(step=GARAGE, race=1, place=3) as g:
        for _ in range(3):
            if "TUNE" in next(g.text(y) for y in (2, 3, 4) if "^" in g.text(y)[0]):
                break
            g.press("down")
        g.expect("NEVER USES A SLOT", 10)
        g.press("a")
        g.tick(60)
        a = SYM["_run"] + RUN["tune"]
        assert sum(g.mem[a:a + 4]) == 1 and g.mods() == [255] * 3


def strikes():
    """A lost race costs a strike and is run again; an act clears one."""
    with resume(race=2, strikes=1) as g:
        g.start_race()
        g.finish(4)
        g.expect("RUN THIS RACE AGAIN", 15)
        g.press("a")
        g.expect("GOAL:")
        assert g.run("race") == 2 and g.run("strikes") == 2
        g.start_race()
        g.finish(3)
        g.expect("-1 STRIKE", 15)
        assert g.run("strikes") == 1
    with resume(race=8, strikes=2) as g:
        g.start_race()
        g.finish(2)
        g.expect("STRIKES WIPED", 15)
        assert g.run("strikes") == 0            # three real tries at Zero
    with resume(race=6, strikes=2) as g:        # act three wants the top two
        g.expect("FINISH TOP 2", 6)
        g.start_race()
        g.finish(3)
        g.expect("STRIKE THREE", 14)
        g.press("a")
        g.expect("STATIC", 1)
        g.press("a")
        g.expect("NEW GAME", 11)
        assert not g.mem[SYM["_save"] + SAVE["has_run"]]


def choose(g, n):
    while "A:CHOOSE" not in g.text(17):
        g.press("a")
    g.press(*["down"] * n, "a")


def story():
    """Every scene, its effects, and a grayed-out choice you cannot afford."""
    for race, hearts, n, after in ((0, 0, 0, 1), (2, 1, 0, 2), (5, 4, 0, 5), (5, 4, 2, 3),
                                   (5, 1, 0, 2), (6, 3, 2, 1), (8, 4, 0, 4)):
        with resume(step=STORY, race=race, hearts=hearts) as g:
            choose(g, n)
            assert g.run("hearts") == after, (race, n, g.run("hearts"))
    with resume(step=STORY, race=2, hearts=1) as g:
        choose(g, 1)                            # no mod to give
        g.expect("A:CHOOSE", 17)
    with resume(step=STORY, race=2, hearts=1, mods=[NITRO, DICE, 255]) as g:
        choose(g, 1)
        assert g.run("hearts") == 3 and g.mods() == [NITRO, 255, 255]
    with resume(step=STORY, race=0, cred=[20, 0]) as g:
        choose(g, 0)
        g.expect("A:CHOOSE", 17)
        assert g.run("cred") == 20
    with resume(step=STORY, race=8, hearts=2) as g:
        choose(g, 0)
        g.press("a")
        g.expect("MY DEBT")
    with resume(step=STORY, race=8, hearts=3) as g:
        choose(g, 0)
        g.press("a")
        g.expect("I'M ON YOUR")
        g.press("a")
        g.expect("FINAL: ZERO", 0)
        g.expect("ON YOUR SIDE")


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
            g.expect("SABLE IS AT ZERO", 11)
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
            assert g.mem[0, 0xA200 + 5] == cars  # saved before you press A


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
            for _ in range(12):
                if "CHAMPION" in g.text(4):
                    break
                g.press("a")
            g.expect("CHAMPION", 4)
            g.expect("NEW GAME + OPEN", 14)
            g.press("a")
            assert ("STATIC" in g.text(1)) == (bit != 0)
            while "NEW GAME" not in g.text(11):
                g.press("a")
            s = SYM["_save"]
            assert g.mem[s + SAVE["endings"]] == 1 << bit
            assert g.mem[s + SAVE["won"]] == 1 and g.mem[s + SAVE["plus"]] == 1


def plus():
    """New Game + reverses every circuit."""
    ram = battery(won=1, plus=1)
    with Game(ram) as g:
        g.press("up", "a")
        g.expect("PICK YOUR CAR", 0)
        g.press("a")
        while "GOAL:" not in g.text(6):
            g.press("a")
        a = SYM["_run"] + RUN["track"]
        flags = [t >> 7 for t in g.mem[a:a + 10]]
        assert g.run("plus") == 1 and flags == [1] * 8 + [0, 1]
        g.expect("REVERSE", 3)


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
        assert g.mem[s + 4:s + 12] == [4, 15, 0, 10, 5, 0, 1, 1]
        assert g.word(s + 12) == 1295 and not g.mem[s + SAVE["has_run"]]
        assert bytes(g.mem[0, 0xA100:0xA140]) == bytes(v3)      # untouched
    v1 = bytearray(55)
    v1[:12] = b"TRQ1" + bytes([1, 15, 7, 9, 2, 1, 1, 0])
    v1[-1] = checksum(v1[:-1])
    old = bytearray(8192)
    old[:55] = v1
    with Game(old) as g:
        assert g.mem[SYM["_save"] + 4:SYM["_save"] + 12] == [4, 7, 0, 9, 2, 1, 1, 0]
    shelves = []
    for _ in range(2):
        with resume(step=GARAGE, race=3, place=1) as g:
            shelves.append([g.text(y) for y in (2, 3, 4)])
    assert shelves[0] == shelves[1]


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
                    mods=[race, race + 3, race + 6], tune=[3, 3, 3, 3]) as g:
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
    main([new_game, one_choice, garage, strikes, story, bets, endings, plus, saves, text_fits])
