"""Shared helpers for the headless ROM tests (PyBoy, no files written).

Tests start from a prepared battery save instead of clicking through a whole
season, so any screen or race can be checked on its own in a few seconds.
"""
import io
from pathlib import Path

from pyboy import PyBoy

ROM = Path("build/torquerivals.gbc")
SYM = {}
for _line in ROM.with_suffix(".noi").read_text().splitlines():
    _f = _line.split()
    if len(_f) == 3 and _f[0] == "DEF":
        SYM[_f[1]] = int(_f[2], 16)

# Byte offsets in the packed structures of src/common.h and src/race.h.
RUN = dict(ride=0, race=1, retries=2, hearts=3, cred=4, score=6, bet=8, prize=9,
           front=10, rear=11, mods=12, tune=15, plus=19, step=20, result=21,
           place=22, track=23, twist=33, seed=43, strikes=45, won=46,
           name=47, dares=50, damage=51, time=53, unranked=57)
RUN_SIZE = 58
SAVE = dict(version=4, unlocked=5, endings=6, played=7, won=8, plus=11, song=12, has_run=13)
SAVE_SIZE = 15 + 2 * RUN_SIZE
SRAM = 0x600            # offset of the current save slot in battery RAM
BOARDS = 0x1000         # the leaderboards, in the same RAM
BOARDS_SIZE = 237
TIME, DARES, DAMAGE, CRED = range(4)
RACE, GARAGE, STORY, END = range(4)
CLEAR, RAIN, TRAPS, TURBO, BOUNTY, PATROL = range(6)
CROSSFIRE, BRUTE, STILETTO, VOLT = range(4)
(RICOCHET, DICE, OVERCLOCK, NITRO, SLIPSTREAM, LONGBURN, SPIKE, SCRAP, GHOST,
 TWIN, LEECH, SHOCK, AUTOREPAIR, GLASS, OVERDRIVE, PHANTOM) = range(16)

CAR = SYM["_cars"]
CAR_SIZE = (SYM["_cam_x"] - CAR) // 5
assert CAR_SIZE == 59, "Car layout changed: update the offsets below"
C = dict(x=0, y=2, vx=4, vy=6, speed=8, angle=10, state=11, hp=14, hp_max=15, boost=16,
         boost_t=18, ammo=21, ammo_max=23, cool=24, drift=27, passed=30, next=31, timer=32,
         spin=33, emp=34, invuln=35, place=38, finish=39, top=43, base_top=45, px=55, py=57)
PLAYER, ENF = 0, 4
OFF, RACING, WRECKED, FINISHED = range(4)


def checksum(data):
    value = 0x5A
    for b in data:
        value = ((value << 1 | value >> 7) ^ b) & 255
    return value


def battery(unlocked=7, won=0, plus_unlocked=0, champ=None, **run):
    """An 8KB save with a season in progress. Lists fill consecutive bytes."""
    save = bytearray(SAVE_SIZE)
    save[:5] = b"TRQ1" + bytes([8])
    save[5] = unlocked
    save[SAVE["won"]] = won
    save[9] = save[10] = 1
    save[SAVE["plus"]] = plus_unlocked
    save[SAVE["has_run"]] = 1
    pack(save, SAVE["has_run"] + 1, run)
    if champ:
        pack(save, SAVE["has_run"] + 1 + RUN_SIZE, dict(champ, step=END))
    save[-1] = checksum(save[:-1])
    ram = bytearray(8192)
    ram[SRAM:SRAM + SAVE_SIZE] = save
    return ram


def pack(save, at, run):
    state = dict(front=0, rear=2, mods=[255] * 3, cred=[60, 0], place=2,
                 track=list(range(8)) + [0x83, 8], seed=[17, 34],
                 name=list(b"TST"))      # signed, so a record only asks to confirm
    state.update(run)
    for key, value in state.items():
        for i, v in enumerate(value if isinstance(value, (list, tuple)) else [value]):
            save[at + RUN[key] + i] = v


class Game:
    def __init__(self, ram=None, sound=False):
        self.pb = PyBoy(io.BytesIO(ROM.read_bytes()), window="null", cgb=True,
                        ram_file=io.BytesIO(bytes(ram)) if ram else None, sound_emulated=sound)
        self.pb.set_emulation_speed(0)
        self.mem = self.pb.memory
        self.tick(170)

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.pb.stop(save=False)

    def tick(self, n):
        self.pb.tick(n, False)

    def press(self, *keys):
        for key in keys:
            self.pb.button_press(key)
            self.tick(4)
            self.pb.button_release(key)
            self.tick(14)

    def text(self, row, base=0x9800):
        a = base + row * 32
        return "".join(chr(t + 32) if t < 64 else "^" for t in self.mem[0, a:a + 20])

    def hud(self):
        return self.text(0, 0x9C00)

    def screen(self):
        return "\n".join(self.text(i) for i in range(18))

    def expect(self, label, row=None):
        found = self.screen() if row is None else self.text(row)
        assert label in found, f"missing {label!r}\n{self.screen()}"

    def sym(self, name, value=None):
        if value is not None:
            self.mem[SYM["_" + name]] = value
        return self.mem[SYM["_" + name]]

    def word(self, addr):
        return self.mem[addr] + (self.mem[addr + 1] << 8)

    def put(self, addr, value):
        self.mem[addr] = value & 255
        self.mem[addr + 1] = value >> 8 & 255

    def run(self, key, value=None):
        addr = SYM["_run"] + RUN[key]
        if value is not None:
            self.mem[addr] = value
        return self.word(addr) if key in ("cred", "score", "damage", "time") else self.mem[addr]

    def score(self, board, row):
        """(initials, score, tenths of a second) on a leaderboard, from battery RAM."""
        a = 0xA000 + BOARDS + 6 + (board * 5 + row) * 7
        return bytes(self.mem[0, a:a + 3]).decode(), self.ram_word(a + 3), self.ram_word(a + 5)

    def lap(self, track, reverse=0):
        a = 0xA000 + BOARDS + 6 + 140 + (track + 9 * reverse) * 5
        return bytes(self.mem[0, a:a + 3]).decode(), self.ram_word(a + 3)

    def ram_word(self, addr):
        return self.mem[0, addr] + (self.mem[0, addr + 1] << 8)

    def ram(self):
        return bytearray(self.mem[0, 0xA000:0xBFFF]) + bytearray(1)     # PyBoy cannot slice to the end

    def mods(self):
        a = SYM["_run"] + RUN["mods"]
        return list(self.mem[a:a + 3])

    def car(self, i, key, value=None):
        addr = CAR + i * CAR_SIZE + C[key]
        wide = key in ("x", "y", "vx", "vy", "speed", "top", "base_top", "px", "py")
        if value is not None:
            self.put(addr, value) if wide else self.mem.__setitem__(addr, value)
        return self.word(addr) if wide else self.mem[addr]

    def gate(self, n):
        return tuple(self.word(SYM["_wp_" + axis] + n * 2) for axis in "xy")

    def warp(self, i, x, y, angle=None, speed=0):
        self.car(i, "x", x << 4)
        self.car(i, "y", y << 4)
        self.car(i, "px", x)
        self.car(i, "py", y)
        self.car(i, "vx", 0)
        self.car(i, "vy", 0)
        self.car(i, "speed", speed)
        if angle is not None:
            self.car(i, "angle", angle)

    def resume(self):
        self.press("a")

    def to_track(self):
        """The track screen takes a moment to draw."""
        for _ in range(90):
            if "A:NEXT" in self.text(17):
                break
            self.tick(1)
        self.tick(20)
        self.expect("A:NEXT", 17)

    def to_grid(self):
        """From the track screen to the rivals screen, or stay there."""
        if "A:RACE!" in self.text(17):
            return
        self.to_track()
        self.press("a")
        self.tick(10)
        self.expect("A:RACE!", 17)

    def start_race(self, go=True, dare=0):
        """From the briefing to GO (or just after the race screen appears)."""
        self.to_grid()
        self.press("a")
        if "DARES" in self.text(0):
            self.press(*["down"] * dare, "a")
        for _ in range(200):
            if self.sym("hud_split"):
                break
            self.tick(1)
        assert self.sym("hud_split")
        if go:
            self.tick(135)

    def finish(self, place=1, kills=0, record=False):
        """Put the player on the last gate, in the given place. The jump makes a silly lap time, so
        it only counts as a lap record if you ask for one."""
        for i in range(1, place):
            self.car(i, "state", FINISHED)
            self.car(i, "finish", i)
        self.sym("finish_count", place - 1)
        self.sym("race_kills", kills)
        self.car(0, "passed", self.sym("wp_count") * self.sym("track_laps"))
        self.car(0, "next", 0)
        self.car(0, "state", RACING)
        self.car(0, "invuln", 200)
        self.warp(0, *self.gate(0))
        for _ in range(60):
            self.tick(10)
            if not self.sym("hud_split"):
                break
            if not record:
                self.put(SYM["_race_best_lap"], 60000)
        self.tick(20)
        self.expect("CLEARED" if place <= goal(self.run("race")) else "NOT ENOUGH", 0)
        assert self.sym("race_place") == place


def goal(race):
    return 1 if race == 9 else 2 if race >= 6 else 3


def resume(**kw):
    game = Game(battery(**kw))
    game.resume()
    return game


def main(tests):
    """Run the named tests, or all of them."""
    import sys
    names = sys.argv[1:] or [t.__name__ for t in tests]
    for test in tests:
        if test.__name__ in names:
            test()
            print("PASS", test.__name__ + ":", test.__doc__.splitlines()[0], flush=True)
