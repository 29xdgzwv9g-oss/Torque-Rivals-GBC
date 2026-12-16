"""Headless ROM regression checks. Run on a normal build, or pass --autopilot
on a clean -DAUTOPILOT build to drive all nine circuits independently.
"""
import io
import sys
from pathlib import Path

from pyboy import PyBoy

ROM = Path("build/torquerivals.gbc")
SYMBOLS = {}
for line in ROM.with_suffix(".noi").read_text().splitlines():
    fields = line.split()
    if len(fields) == 3 and fields[0] == "DEF":
        SYMBOLS[fields[1]] = int(fields[2], 16)

# Byte offsets in the packed GBDK Car structure; fail on a layout change.
CAR = SYMBOLS["_cars"]
SIZE = (SYMBOLS["_cam_x"] - CAR) // 5
assert SIZE == 59
SPEED, ANGLE, STATE, HP, BOOST_T, AMMO = 8, 10, 11, 14, 18, 21
DRIFT, PASSED, NEXT, TIMER, EMP, INVULN = 27, 30, 31, 32, 34, 35
PX, PY = 55, 57


def word(addr):
    return mem[addr] + (mem[addr + 1] << 8)


def put(addr, value):
    mem[addr:addr + 2] = [value & 255, value >> 8]


def press(key):
    pb.button_press(key)
    pb.tick(4, False)
    pb.button_release(key)
    pb.tick(12, False)


def text(row, base=0x9800):
    a = base + row * 32
    return "".join(chr(t + 32) for t in mem[0, a:a + 20])


def warp(x, y):
    put(CAR, x << 4)
    put(CAR + 2, y << 4)
    put(CAR + PX, x)
    put(CAR + PY, y)
    mem[CAR + 4:CAR + 10] = [0] * 6


def gate(n):
    return tuple(word(SYMBOLS["_wp_" + axis] + n * 2) for axis in "xy")


def start(track, hunter):
    pb.tick(150, False)
    for direction in ("down", "down", "up", "up"):
        press(direction)
        assert mem[1, 0x9800 + 12 * 32 + 6] == 6
    run = SYMBOLS["_run"]
    for _ in range(24):
        if "STREET HUB" in text(0):
            mem[run + 1] = min(track, 6)
        if "NEXT RACE" in text(0):
            break
        press("a")
    assert "NEXT RACE" in text(0)
    mem[run + 21] = track
    mem[run + 22] = 1  # guaranteed Market after the free draft
    mem[run + 23] = 0
    mem[SYMBOLS["_race_enforcer"]] = hunter
    press("a")
    for _ in range(120):
        if mem[SYMBOLS["_hud_split"]]:
            break
        pb.tick(1, False)
    assert mem[SYMBOLS["_hud_split"]]
    pb.tick(100, False)  # still in countdown


def regression():
    start(3, 0)
    for i in range(1, 5):
        mem[CAR + i * SIZE + STATE] = 0
    pb.tick(48, False)
    assert mem[CAR + PASSED] == 0  # grid is in the box, not over the line
    press("b")
    press("down")
    assert mem[CAR + AMMO:CAR + AMMO + 2] == [mem[CAR + 23] - 1] * 2
    press("start")
    assert "PAUSED" in text(0) and "[1] [2] [3]" in text(5)
    press("start")
    assert mem[SYMBOLS["_hud_split"]]
    x, y = gate(0)
    warp(x, y - 48)  # outer pit lane
    mem[CAR + HP] = 1
    mem[CAR + AMMO:CAR + AMMO + 2] = [0, 0]
    put(CAR + SPEED, 200)
    pb.tick(10, False)
    assert mem[CAR + PASSED] == 1 and mem[CAR + HP] == 4
    assert mem[CAR + AMMO:CAR + AMMO + 2] == [2, 2]
    assert word(CAR + SPEED) <= word(CAR + 43) // 2
    warp(x + 45, y)
    mem[CAR + ANGLE] = 32
    put(CAR + SPEED, word(CAR + 43))
    pb.button_press("a")
    pb.button_press("right")
    pb.tick(46, False)
    assert mem[CAR + DRIFT] and not mem[CAR + BOOST_T]
    pb.button_release("right")
    pb.tick(6, False)
    assert not mem[CAR + DRIFT] and mem[CAR + BOOST_T]
    pb.button_release("a")
    pb.tick(45, False)
    assert not mem[CAR + BOOST_T]
    for n in (2, 5):  # miss one, then two
        warp(*gate(n))
        pb.tick(12, False)
        assert mem[CAR + NEXT] == n + 1 and mem[CAR + PASSED] == n + 1
    # Miss the finish itself and advance at b. Count one lap, not two.
    count = mem[SYMBOLS["_wp_count"]]
    mem[CAR + PASSED] = count
    mem[CAR + NEXT] = 0
    warp(*gate(1))
    pb.tick(12, False)
    assert mem[CAR + PASSED] == count + 2 and word(SYMBOLS["_race_best_lap"])
    mem[CAR + STATE] = 2
    mem[CAR + TIMER] = 2
    mem[CAR + ANGLE] = 191
    pb.tick(12, False)
    assert mem[CAR + STATE] == 1 and mem[CAR + INVULN]
    assert (word(CAR + PX), word(CAR + PY)) == gate(1)
    assert mem[CAR + ANGLE] == 64
    mem[CAR + ANGLE] = 192
    pb.tick(60, False)
    for _ in range(12):
        pb.tick(2, False)
        if "WRONG WAY!" in text(0, 0x9C00):
            break
    else:
        raise AssertionError("Missing wrong-way warning")
    # A continuous electric tile should apply its entry penalty only once.
    address = SYMBOLS["_track_map"] + (gate(1)[1] // 16) * mem[SYMBOLS["_track_w"]] + gate(1)[0] // 16
    mem[CAR + INVULN] = 0
    hp = mem[CAR + HP]
    mem[address] = 7
    pb.tick(20, False)
    assert mem[CAR + HP] == hp - 2 and mem[CAR + EMP]
    press("start")
    press("select")
    pb.tick(40, False)
    assert "RESULTS" in text(0)
    run = SYMBOLS["_run"]
    mem[run + 11:run + 14] = [1, 13, 3]
    put(run + 4, 500)
    press("a")
    pb.tick(20, False)
    assert "UPGRADE DRAFT" in text(0) and "MODS:3/3" in text(6)
    press("down")
    press("down")
    press("a")
    pb.tick(20, False)
    assert "BLACK MARKET" in text(0) and word(run + 4) == 500
    put(run + 4, 0)
    pb.button_press("a")
    pb.tick(75, False)
    pb.button_release("a")
    pb.tick(4, False)
    press("start")
    assert "NOT ENOUGH CRED" in text(14)
    press("a")
    assert "NOT ENOUGH CRED" not in text(14)
    put(run + 4, 500)
    press("a")
    assert "IN:" in text(9) and "OUT[1]" in text(13)
    incoming, outgoing = text(10), text(14)
    press("down")
    assert incoming == text(10) and outgoing != text(14)
    press("b")
    assert word(run + 4) == 500 and mem[run + 12] == 13
    press("a")
    press("down")
    press("a")
    assert word(run + 4) < 500 and mem[run + 12] != 13
    print("PASS: title, both slots, pause, pit, drift, gates, respawn, wrong way, zap, warnings, mod swap")


def drive(track):
    start(track, 1)
    pb.tick(60, False)
    frame = SYMBOLS["_frame_count"]
    steps = 0
    for block in range(80):
        old = mem[frame]
        pb.tick(180, False)
        if not mem[SYMBOLS["_hud_split"]]:
            break
        # Sample the hardware OAM, counting the full height even for
        # partly transparent objects. The HUD hides all sprites below 128.
        objects = mem[0xFE00:0xFEA0]
        assert not any(objects[36 * 4::4])
        lines = [0] * 128
        for y in objects[::4]:
            for line in range(max(0, y - 16), min(y, 128)):
                lines[line] += 1
        assert max(lines) <= 10
        steps += (mem[frame] - old) % 256
    else:
        raise AssertionError(f"track {track}: did not finish")
    best = word(SYMBOLS["_race_best_lap"])
    assert best > 0
    assert steps / (3 * block) >= 29
    print(f"Track {track + 1}: {steps / (3 * block):.2f} updates/s, "
          f"best lap {best / 60:.1f}s, place {mem[SYMBOLS['_race_place']]}", flush=True)


if __name__ == "__main__":
    for index in range(9 if "--autopilot" in sys.argv else 1):
        pb = PyBoy(io.BytesIO(ROM.read_bytes()), window="null", cgb=True, sound_emulated=False)
        pb.set_emulation_speed(0)
        mem = pb.memory
        try:
            if "--autopilot" in sys.argv:
                drive(index)
            else:
                regression()
        finally:
            pb.stop(save=False)
