"""Race feel and fairness checks on a normal build, plus full-course drives.

    python3 tools/race_test.py               all checks
    python3 tools/race_test.py oil enforcer  some of them
    python3 tools/race_test.py --drive 0 1 2 autopilot builds only: drive these
                                             courses (0-8 forward, 9-17 reversed)
"""
import json
import sys

from gbtest import *

BALANCE = json.loads((Path(__file__).parents[1] / "data/balance.json").read_text())
PAY, DUEL = BALANCE["pay"], BALANCE["duel"]

STRAIGHT = 1            # gate at the start of a long, clear stretch


def race(alone=False, **kw):
    kw.setdefault("race", 0)
    g = resume(**kw)
    g.start_race()
    if alone:
        for i in range(1, 5):
            g.car(i, "state", OFF)
    return g


def controls():
    """Both weapons, pause sheet, pit lane, wrong-way warning, shock tiles."""
    with race(alone=True, track=[3] * 10) as g:
        assert g.car(0, "passed") == 0
        g.press("b", "down")
        full = g.car(0, "ammo_max")
        assert [g.mem[CAR + C["ammo"] + i] for i in (0, 1)] == [full - 1] * 2
        g.press("start")
        g.expect("PAUSED", 0)
        g.expect("BLASTER", 1)
        g.press("start")
        assert g.sym("hud_split")
        x, y = g.gate(0)
        g.warp(0, x, y - 48, speed=200)         # the gold lane
        g.car(0, "hp", 1)
        g.mem[CAR + C["ammo"]] = 0
        g.tick(10)
        assert g.car(0, "hp") == 6 and g.mem[CAR + C["ammo"]] == 2
        assert g.car(0, "speed") <= g.car(0, "top") // 2
        g.warp(0, *g.gate(1), angle=192)
        g.car(0, "next", 2)
        for _ in range(60):
            g.tick(2)
            if "WRONG WAY!" in g.hud():
                break
        else:
            raise AssertionError("missing wrong-way warning")
        x, y = g.gate(1)
        g.warp(0, x, y)
        g.car(0, "invuln", 0)
        hp = g.car(0, "hp")
        g.mem[SYM["_track_map"] + (y // 16) * g.sym("track_w") + x // 16] = 19
        g.tick(20)
        assert g.car(0, "hp") == hp - 2         # once, not every step


def song_at(g):
    """Which row of the song is playing (hUGEDriver counts orders in twos)."""
    a = SYM["_hUGE_mute_mask"]
    return g.mem[a + 6] // 2 * 64 + g.mem[a + 5]


def music():
    """Race songs loop on the beat, and a pause carries on from the same note."""
    for number, end, start, ticks in ((0, 328, 59, 4), (3, 239, 0, 4), (6, 415, 0, 3), (9, 873, 338, 3)):
        with resume(race=number) as g:
            g.start_race(go=False)
            g.tick(20)
            for _ in range(end * ticks + 60):
                row = song_at(g)
                g.tick(1)
                if song_at(g) < row:
                    break
            assert (row, song_at(g)) == (end - 1, start), (number, row, song_at(g))
    with race(alone=True) as g:
        g.pb.button_press("start")
        g.tick(12)
        g.pb.button_release("start")
        g.expect("PAUSED", 0)
        row = song_at(g)
        g.tick(200)
        assert song_at(g) == row > 0
        g.press("start")
        g.tick(30)
        assert row < song_at(g) < row + 20


def gates():
    """Skipped gates still count, and a missed finish line is one lap, not two."""
    with race(alone=True, track=[3] * 10) as g:
        for n in (2, 5):
            g.warp(0, *g.gate(n))
            g.tick(12)
            assert g.car(0, "passed") == n + 1
        count = g.sym("wp_count")
        g.car(0, "passed", count)
        g.car(0, "next", 0)
        g.warp(0, *g.gate(1))
        g.tick(12)
        assert g.car(0, "passed") == count + 2 and g.word(SYM["_race_best_lap"])
        g.car(0, "state", WRECKED)
        g.car(0, "timer", 2)
        g.tick(12)
        assert g.car(0, "state") == RACING and g.car(0, "invuln")


def slide(g):
    x, y = g.gate(0)
    g.warp(0, x + 45, y, angle=32, speed=g.car(0, "top"))
    g.car(0, "boost_t", 0)
    g.pb.button_press("a")
    g.pb.button_press("right")
    for steps in range(1, 60):
        g.tick(2)
        if g.car(0, "drift") >= g.sym("drift_need"):
            break
    g.pb.button_release("right")
    for _ in range(8):
        g.tick(1)
        if g.car(0, "boost_t"):
            break
    g.pb.button_release("a")
    return steps, g.car(0, "boost_t")


def slides():
    """Linked slides grow, walls break the link, Stiletto charges faster."""
    with race(alone=True, track=[3] * 10) as g:
        slow, first = slide(g)
        g.tick(4)
        _, second = slide(g)
        assert g.sym("slide_chain") == 2 and second > first
        assert not g.sym("race_turbo")          # a slide never breaks the no-turbo dare
        for _ in range(12):
            g.tick(2)
            if "SLIDE X2!" in g.hud():
                break
        else:
            raise AssertionError("missing slide callout")
        g.sym("slide_window", 0)
        _, third = slide(g)
        assert g.sym("slide_chain") == 1 and third < second
    with race(alone=True, ride=STILETTO, track=[3] * 10) as g:
        quick, _ = slide(g)
        assert quick < slow * 0.8, (quick, slow)


def shoot_past(g, offset, shots):
    """Fire along a parked rival, `offset` pixels off target. Returns hits."""
    lucky = hits = 0
    for _ in range(shots):
        x, y = g.gate(STRAIGHT)
        g.warp(0, x - 60, y, angle=64)
        g.warp(1, x, y + offset, angle=64)
        g.car(1, "state", RACING)
        g.car(1, "passed", g.car(0, "passed"))  # close by, so nobody drops in
        g.car(1, "hp", 90)
        g.car(1, "invuln", 0)
        g.car(1, "emp", 200)
        g.mem[CAR + CAR_SIZE + 20] = 255            # a slick would stop the shot
        g.car(0, "boost_t", 0)
        g.mem[CAR + C["ammo"]] = 9
        g.mem[CAR + C["cool"]] = 0
        before = g.sym("race_lucky")
        g.pb.button_press("b")
        g.tick(3)
        g.pb.button_release("b")
        for _ in range(12):
            g.tick(2)
            g.warp(1, x, y + offset, angle=64)
            g.mem[CAR + CAR_SIZE + 37] = 0      # not "stuck", just parked
            g.warp(0, x - 60, y, angle=64)
        damage = 90 - g.car(1, "hp")
        if g.sym("race_lucky") > before:
            lucky += 1
            assert damage == 4, damage          # double a 2-damage bolt
        else:
            assert damage in (0, 2), damage
        hits += damage > 0
    return hits, lucky


def lucky():
    """Lucky Strike: a near miss curves in for double damage, now and then."""
    with race(alone=True, track=[3] * 10) as g:
        hits, luck = shoot_past(g, 16, 40)      # every one of these would miss
        assert hits == luck and 3 <= luck <= 16, (hits, luck)
        hits, luck = shoot_past(g, 0, 20)
        assert hits == 20 and luck >= 2, (hits, luck)
        hits, luck = shoot_past(g, 40, 12)      # nowhere near: never lucky
        assert not hits and not luck


def takedown():
    """A wreck gives a turbo and a flame; three flames bring the Enforcer."""
    with race(alone=True, track=[3] * 10) as g:
        x, y = g.gate(STRAIGHT)
        g.warp(0, x, y, angle=64)
        g.car(0, "passed", g.sym("wp_count") + STRAIGHT + 1)
        g.car(0, "next", STRAIGHT + 1)
        g.tick(60)
        for n in range(1, 4):
            g.warp(0, x, y, angle=64)
            g.warp(1, x + 30, y, angle=64)
            g.car(1, "passed", g.car(0, "passed"))
            g.car(1, "state", RACING)
            g.car(1, "invuln", 0)
            g.car(1, "hp", 1)
            g.car(0, "boost", 0)
            g.mem[CAR + C["cool"]] = 0
            g.mem[CAR + C["ammo"]] = 9
            g.press("b")
            g.tick(20)
            assert g.sym("race_kills") == n and g.sym("race_heat") == n
            assert g.car(0, "boost") >= 32
        for _ in range(100):
            g.tick(5)
            if "3 WRECKS! ENFORCER!" in g.hud():
                break
        else:
            raise AssertionError("no Enforcer")
        assert g.car(ENF, "state") == RACING


def boss():
    """Wrecking Zero always brings the Enforcer, flames or not."""
    with resume(race=9) as g:
        g.start_race()
        rivals = list(g.mem[SYM["_race_rival"]:SYM["_race_rival"] + 3])
        zero = 1 + rivals.index(5)
        for i in range(1, 4):
            if i != zero:
                g.car(i, "state", OFF)
        x, y = g.gate(STRAIGHT)
        g.car(0, "passed", g.sym("wp_count") + STRAIGHT + 1)
        g.car(0, "next", STRAIGHT + 1)
        a = g.car(0, "angle")
        for _ in range(12):
            g.warp(0, x, y)
            g.tick(6)
        # Point the shot at him wherever the track goes from here.
        nx, ny = g.gate(STRAIGHT + 1)
        dx, dy = nx - x, ny - y
        far = max(abs(dx), abs(dy))
        spot = (x + dx * 26 // far, y + dy * 26 // far)
        angle = 64 if abs(dx) > abs(dy) and dx > 0 else 192 if abs(dx) > abs(dy) else 128 if dy > 0 else 0
        for _ in range(12):
            g.warp(0, x, y, angle=angle)
            g.warp(zero, *spot, angle=angle)
            g.car(zero, "state", RACING)
            g.car(zero, "passed", g.car(0, "passed"))
            g.car(zero, "invuln", 0)
            g.car(zero, "hp", 1)
            g.mem[CAR + C["cool"]] = 0
            g.press("b")
            if g.sym("race_kills"):
                break
        assert g.sym("race_kills") == 1
        for _ in range(120):
            g.warp(0, x, y, angle=angle)
            g.tick(5)
            if "ZERO DOWN! ENFORCER!" in g.hud():
                break
        else:
            raise AssertionError("the Enforcer ignored the boss")
        assert g.car(ENF, "state") == RACING
        # Again, right after the Enforcer himself was wrecked.
        g.sym("race_kills", 0)
        for target in (ENF, zero):
            kills = g.sym("race_kills")
            for _ in range(20):
                g.warp(0, x, y, angle=angle)
                g.warp(target, *spot, angle=angle)
                g.car(0, "hp", 20)
                g.car(target, "state", RACING)
                g.car(target, "passed", g.car(0, "passed"))
                g.car(target, "invuln", 0)
                g.car(target, "hp", 1)
                g.mem[CAR + C["cool"]] = 0
                g.press("b")
                if g.sym("race_kills") > kills:
                    break
            assert g.sym("race_kills") == kills + 1
            assert g.car(ENF, "state") == WRECKED
        for _ in range(120):
            g.warp(0, x, y, angle=angle)
            g.car(0, "hp", 20)
            g.tick(5)
            if "ZERO DOWN! ENFORCER!" in g.hud():
                break
        else:
            raise AssertionError("no second Enforcer")
        assert g.car(ENF, "state") == RACING


def oil():
    """One live slick per rival, turbo cuts through, no spin straight after a spin."""
    drops = SYM.get("_drops")
    with race(alone=True, track=[3] * 10, front=0, rear=4) as g:
        def cross(boost):
            x, y = g.gate(STRAIGHT)
            g.warp(0, x, y, angle=64)
            g.mem[CAR + C["cool"] + 1] = 0
            g.mem[CAR + C["ammo"] + 1] = 9
            g.press("down")
            g.warp(1, x - 6, y, angle=64)
            g.car(1, "state", RACING)
            g.car(1, "invuln", 0)
            g.car(1, "spin", 0)
            g.car(1, "boost_t", boost)
            g.warp(0, x + 100, y)
            spun = 0
            for _ in range(6):
                g.tick(1)
                spun |= g.car(1, "spin")
            return spun
        assert not cross(30)
        g.tick(4)
        assert cross(0)
        assert not cross(0)                     # still has grip from the last one
    # Watch Jinx lead the player for a while: slicks must be far apart.
    with race(track=[3] * 10, seed=[5, 5]) as g:
        gaps, last = [], None
        for i in (1, 3, 4):
            g.car(i, "state", OFF)
        g.mem[CAR + 2 * CAR_SIZE + 20] = W_OIL  # weapon[REAR]
        for t in range(500):
            ammo = g.mem[CAR + 2 * CAR_SIZE + C["ammo"] + 1]
            if last is not None and ammo < last:
                gaps.append(t)
            last = ammo
            px, py = g.car(2, "px"), g.car(2, "py")
            g.warp(0, px - 60, py, angle=64)    # sit right behind them
            g.car(0, "invuln", 0)
            g.tick(2)
        assert all(b - a >= 100 for a, b in zip(gaps, gaps[1:])), gaps


W_OIL = 4


def enforcer():
    """Never turns around, warns before firing, fires in bursts, then leaves."""
    with race(track=[3] * 10, race=4, twist=[PATROL] * 10) as g:
        for i in (1, 2, 3):
            g.car(i, "state", OFF)
        assert "ENFORCER ON PATROL!" in g.hud()
        g.expect_enf = g.car(ENF, "state") == RACING
        assert g.expect_enf
        # Player parked behind him: he must keep driving the course, no shots.
        g.tick(120)
        x, y = g.gate(3)
        g.car(ENF, "next", 4)
        g.warp(ENF, x + 20, y, angle=64)
        g.car(0, "next", 4)
        g.car(0, "passed", 4)
        g.warp(0, x - 40, y, angle=64)
        g.tick(4)
        ammo = g.mem[CAR + ENF * CAR_SIZE + C["ammo"]]
        for _ in range(30):
            g.car(0, "state", RACING)
            g.warp(0, x - 40, y, angle=64)
            g.tick(4)
            a = g.car(ENF, "angle")
            assert 0 <= a <= 160, f"turned back: {a}"
            assert not g.sym("siren")
            left = g.mem[CAR + ENF * CAR_SIZE + C["ammo"]]
            assert left >= ammo, (_, left, ammo, g.sym("enf_ahead"), g.car(ENF, "next"))
        # Player ahead of him: siren first, damage limited, always a rest.
        hp = 60
        fired = []
        for t in range(260):
            g.car(ENF, "next", 4)
            g.warp(ENF, x - 60, y, angle=64)
            g.car(0, "next", 4)
            g.warp(0, x, y, angle=64)
            g.car(0, "hp", 60)
            before = g.mem[CAR + ENF * CAR_SIZE + C["ammo"]]
            g.tick(2)
            if g.mem[CAR + ENF * CAR_SIZE + C["ammo"]] < before:
                assert g.sym("siren")
                fired.append(t)
        assert fired and len(fired) <= 16, len(fired)
        gaps = [b - a for a, b in zip(fired, fired[1:])]
        assert max(gaps) >= 60, gaps
        # He gives up in the end.
        for _ in range(400):
            g.car(0, "hp", 20)
            g.tick(10)
            if g.car(ENF, "state") == OFF:
                break
        else:
            raise AssertionError("the Enforcer never left")
        assert not g.sym("race_heat")


def no_empty_road():
    """Leave the pack behind and a rival is back on your tail within seconds."""
    with race(track=[3] * 10) as g:
        n = 9
        for i in (1, 2, 3):
            g.warp(i, *g.gate(1))
            g.car(i, "passed", 2)
            g.car(i, "next", 2)
        g.car(0, "passed", n)
        g.car(0, "next", n)
        for t in range(200):
            g.warp(0, *g.gate(n))
            g.car(0, "passed", n)
            g.car(0, "next", n)
            for i in (1, 2, 3):                 # a pack that cannot keep up
                if g.car(i, "passed") < n - 3:
                    g.warp(i, *g.gate(1))
            g.tick(4)
            if "ON YOUR TAIL!" in g.hud():
                break
        else:
            raise AssertionError("nobody came")
        assert t * 4 / 60 < 9
        assert max(g.car(i, "passed") for i in (1, 2, 3)) >= n - 3


def boosts():
    """Nothing that happens on the road takes your boost button away."""
    def fresh():
        g = race(alone=True)
        g.warp(0, *g.gate(1), angle=64, speed=100)
        g.car(0, "invuln", 200)
        g.car(0, "boost", 64)
        return g
    with fresh() as g:                          # a shock: slower, until you boost out of it
        g.car(0, "emp", 60)
        g.tick(4)
        assert g.car(0, "emp")
        g.press("up")
        assert g.car(0, "boost_t") and not g.car(0, "emp")
    with fresh() as g:                          # a spin: the tap waits for it to end
        g.car(0, "spin", 8)
        g.press("up")
        g.tick(12)
        assert g.car(0, "boost_t") and not g.car(0, "spin")
    with fresh() as g:                          # a second turbo adds to the first
        g.press("up")
        first = g.car(0, "boost_t")
        g.car(0, "boost", 64)
        g.press("up")
        assert g.car(0, "boost_t") > first
    with fresh() as g:                          # an empty bar still gives nothing
        g.car(0, "boost", 0)
        g.press("up")
        assert not g.car(0, "boost_t")
    with fresh() as g:                          # a tap inside the freeze of a hit
        g.sym("hitstop", 3)
        g.pb.button_press("up")
        g.tick(2)
        g.pb.button_release("up")
        g.tick(12)
        assert g.car(0, "boost_t")


def messages():
    """A long message is one color, and the flames get their gold back after it."""
    def colors(g):
        return [c & 7 for c in g.mem[1, 0x9C00:0x9C14]]
    with race(race=2) as g:
        g.tick(120)
        assert colors(g) == [0] * 17 + [7] * 3
        n = g.sym("wp_count")
        g.car(0, "passed", n + 2)
        for i in (1, 2, 3):
            g.car(i, "passed", 1)
        for _ in range(900):
            g.tick(1)
            if "ON YOUR TAIL!" in g.hud():
                break
        else:
            raise AssertionError("nobody came")
        assert colors(g) == [0] * 20
        g.tick(150)
        assert colors(g) in ([0] * 17 + [7] * 3, [0] * 20)


def duel():
    """Top two and close on the last lap: both surge, the race never stops, and beating them pays."""
    def last_lap(near, **gaps):
        """Cross the line for the last lap with each car so many gates ahead, some of them near."""
        g = race(race=4)
        lap = g.sym("wp_count") * (g.sym("track_laps") - 1)
        for i in range(1, 5):
            g.car(i, "passed", lap + gaps.get(f"car{i}", -6))
            g.car(i, "state", RACING if i < 4 else OFF)
            g.car(i, "invuln", 200)
            x, y = g.gate(0 if i in near else g.sym("wp_count") // 2)
            g.warp(i, x - 14 * i, y + 20)
        g.car(0, "passed", lap)
        g.car(0, "next", 0)
        g.car(0, "invuln", 200)
        g.warp(0, *g.gate(g.sym("wp_count") // 2))
        g.tick(4)                               # places settle first
        g.warp(0, *g.gate(0))
        return g
    for near, gaps, foe in (((), {}, 0), ((2,), dict(car2=1), 2), ((), dict(car2=1), 0),
                            ((3,), dict(car3=-1), 3), ((1,), dict(car1=-3, car2=-1), 0),
                            ((1, 2), dict(car1=-1, car2=1), 2), ((1, 2), dict(car1=2, car2=1), 0)):
        with last_lap(near, **gaps) as g:
            tops = [g.car(i, "base_top") for i in range(4)]
            frames, said = g.word(SYM["_race_frames"]), 0
            for _ in range(60):
                g.tick(1)
                said += "DUEL VS" in g.hud()
            assert g.sym("race_duel") == foe, (gaps, g.sym("race_duel"))
            assert (said > 30) == bool(foe)
            assert g.word(SYM["_race_frames"]) - frames > 50 and g.mem[0xFF4A] == 128   # never stops
            assert (g.car(0, "boost_t") > 0) == bool(foe)
            for i in range(4):
                assert g.car(i, "base_top") - tops[i] == (DUEL["speed"] if foe and i in (0, foe) else 0)
    for win in (0, 1):
        with last_lap((1,), car1=1) as g:
            g.tick(170)
            cred = g.run("cred")
            g.finish(1 + (not win))
            assert ("DUEL WON" in g.screen()) == bool(win)
            assert g.run("cred") == cred + PAY["act"] + (PAY["first"] + DUEL["pay"] if win else PAY["second"])


def fair_fire():
    """Only one rival at a time may shoot at you, and an ally never does."""
    with race(track=[3] * 10, hearts=0) as g:
        rows = []
        for _ in range(400):
            rows.append(g.sym("fair_cd"))
            g.car(0, "hp", 20)
            g.tick(2)
        starts = [i for i in range(1, len(rows)) if rows[i] > rows[i - 1]]
        assert all(b - a >= 20 for a, b in zip(starts, starts[1:])), starts
    with race(track=[3] * 10, hearts=3) as g:
        assert g.sym("sable_ally") == 1
    with race(track=[3] * 10, hearts=2) as g:
        assert g.sym("sable_ally") == 0


def builds():
    """Mods, set bonuses and cars change what the car can do."""
    def stats(**kw):
        with race(alone=True, **kw) as g:
            return {k: g.car(0, k) for k in ("base_top", "hp_max")} | {
                "ram": g.mem[CAR + 49]}
    base = stats()
    assert stats(ride=BRUTE)["hp_max"] > base["hp_max"] > stats(ride=STILETTO)["hp_max"]
    assert stats(ride=STILETTO)["base_top"] > base["base_top"] > stats(ride=BRUTE)["base_top"]
    assert stats(ride=BRUTE)["ram"] and not base["ram"]
    assert stats(mods=[NITRO, SLIPSTREAM, 255])["base_top"] == base["base_top"] + 10
    assert stats(mods=[SCRAP, GHOST, 255])["hp_max"] == base["hp_max"] + BALANCE["mods"]["set_armor"]
    assert stats(mods=[NITRO, SCRAP, 255]) == base
    with race(alone=True, mods=[TWIN, 255, 255], track=[3] * 10) as g:
        x, y = g.gate(STRAIGHT)
        g.warp(0, x - 40, y, angle=64)
        g.warp(1, x, y, angle=64)
        g.car(1, "state", RACING)
        g.car(1, "hp", 90)
        g.pb.button_press("b")
        g.tick(3)
        g.pb.button_release("b")
        g.tick(16)
        assert 90 - g.car(1, "hp") >= 4


def drive(course):
    """Autopilot: three laps, 30 updates a second, never over 10 sprites a line."""
    track, reverse = course % 9, course // 9
    index = 9 if track == 8 else 1 + track % 8
    twist = [CLEAR] * 10
    if index < 9:
        twist[index] = 1 + (course * 2 + reverse) % 5
    with resume(race=index, track=[track | reverse << 7] * 10, twist=twist,
                ride=course % 3) as g:
        assert index != 9 or track == 8
        g.start_race()
        steps = blocks = 0
        for _ in range(80):
            old = g.sym("frame_count")
            g.tick(180)
            if not g.sym("hud_split"):
                break
            objects = g.mem[0xFE00:0xFEA0]
            lines = [0] * 128
            for y in objects[::4]:
                for line in range(max(0, y - 16), min(y, 128)):
                    lines[line] += 1
            assert max(lines) <= 10
            steps += (g.sym("frame_count") - old) % 256
            blocks += 1
        else:
            raise AssertionError(f"course {course}: did not finish")
        rate = steps / (3 * blocks)
        print(f"course {course:2} twist {twist[index]} car {course % 3}: {rate:.2f} updates/s, "
              f"{g.word(SYM['_race_frames']) / 60:.0f}s, best lap {g.word(SYM['_race_best_lap']) / 60:.1f}s, "
              f"place {g.sym('race_place')}, wrecks {g.sym('race_kills')}, wrecked {g.sym('race_wrecked')}, "
              f"lucky {g.sym('race_lucky')}, enforcer {'down' if g.sym('race_enforcer_down') else '-'}",
              flush=True)
        assert rate >= 29


if __name__ == "__main__":
    if "--drive" in sys.argv:
        for arg in sys.argv[2:] or range(18):
            drive(int(arg))
    else:
        main([controls, music, gates, slides, lucky, takedown, boss, oil, enforcer, no_empty_road,
              boosts, messages, duel, fair_fire, builds])
