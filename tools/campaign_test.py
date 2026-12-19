"""Phase 2 integration tests on a built CGB ROM (PyBoy, no persistent files).

Drive the actual menus. Fast-forward races by placing the car on its last
finish gate; phase1_test.py --autopilot separately drives the full courses.
"""
import io
from contextlib import contextmanager

import phase1_test as gb

RUN, SAVE = gb.SYMBOLS["_run"], gb.SYMBOLS["_save"]
assert SAVE - RUN == 31
RACE, HEAT, CRED = 1, 3, 4
VANCE, SABLE, QUEST = 6, 7, 8
VISITED, TRACK, STOP, MUTATOR = 20, 21, 22, 23
EVENT, MARKET, PIT = range(3)
UNLOCKS = SAVE + 5


@contextmanager
def boot(ram=None):
    gb.pb = gb.PyBoy(io.BytesIO(gb.ROM.read_bytes()), window="null", cgb=True,
                     ram_file=io.BytesIO(ram) if ram else None, sound_emulated=False)
    gb.pb.set_emulation_speed(0)
    gb.mem = gb.pb.memory
    try:
        gb.pb.tick(170, False)
        assert "NEW RUN" in gb.text(11)
        yield gb.mem
    finally:
        gb.pb.stop(save=False)


def buttons(*keys):
    for key in keys:
        gb.press(key)
        gb.pb.tick(14, False)


def expect(label, row=0):
    assert label in gb.text(row), "\n".join(gb.text(i) for i in range(18))


def start(driver=0):
    buttons("a")
    expect("CHOOSE DRIVER")
    buttons(*(["right"] * driver), "a", "a")
    expect("STREET HUB")
    assert gb.mem[RUN] == driver


def route(path):
    buttons("a")
    expect("ROUTE")
    names = [gb.text(3 + i * 3)[3:18].strip() for i in range(3)]
    assert len(set(names)) == 3
    elite, = [i for i in range(3) if "ELITE" in gb.text(4 + 3 * i)]
    if path is None:
        path = elite
    buttons(*(["down"] * path))
    if path == elite:
        expect("BOND", 13)
    if path == EVENT and gb.mem[RUN + RACE] == 2:
        expect("EXTRACTION", 16)
    buttons("a")
    expect("NEXT RACE")
    assert names[path] in gb.text(2)
    assert gb.mem[RUN + STOP] == path
    assert bool(gb.mem[RUN + MUTATOR]) == (path == elite)
    return path


def finish(place=1):
    m = gb.mem
    buttons("a")
    gb.pb.tick(210, False)
    assert m[gb.SYMBOLS["_hud_split"]]
    for i in range(1, place):
        addr = gb.CAR + i * gb.SIZE
        m[addr + gb.STATE] = 3
        m[addr + 39] = i
    m[gb.SYMBOLS["_finish_count"]] = place - 1
    m[gb.CAR + gb.PASSED] = m[gb.SYMBOLS["_wp_count"]] * m[gb.SYMBOLS["_track_laps"]]
    m[gb.CAR + gb.NEXT] = 0
    gb.warp(*gb.gate(0))
    gb.pb.tick(280, False)
    expect("RESULTS")
    assert m[gb.SYMBOLS["_race_place"]] == place


def draft():
    m = gb.mem
    before = gb.word(RUN + CRED), m[RUN + HEAT]
    buttons("a")
    if m[RUN + MUTATOR]:
        expect("ELITE:")
        buttons("a")
        if "IN:" in gb.text(9):
            buttons("a")
        assert any(8 <= x < 12 for x in m[RUN + 11:RUN + 14])
    expect("UPGRADE DRAFT")
    assert len({gb.text(y)[2:].strip() for y in range(9, 12)}) == 3
    buttons("down", "down", "a")
    assert before == (gb.word(RUN + CRED), m[SAVE + 31 + HEAT])  # before stop perks


def campaign():
    with boot() as m:
        start()
        seen = set()
        for tier, path in enumerate((None, EVENT, EVENT, MARKET, PIT, EVENT)):
            expect("STREET HUB")
            assert m[RUN + RACE] == tier
            path = route(path)
            track = m[RUN + TRACK]
            assert track < 8 and track not in seen
            seen.add(track)
            assert m[RUN + VISITED] == sum(1 << t for t in seen)
            assert m[gb.SYMBOLS["_race_rival"]] == 1
            if tier == 0:
                assert m[RUN + SABLE] == 1 and m[gb.SYMBOLS["_race_enforcer"]]
            if tier == 3:
                assert m[UNLOCKS] == 3 and m[RUN + QUEST] and m[gb.SYMBOLS["_race_enforcer"]]
                state = io.BytesIO()
                gb.pb.save_state(state)
                finish(3)
                expect("EXTRACTION FAILED", 6)
                assert m[UNLOCKS] == 3 and not m[RUN + QUEST]
                state.seek(0)
                gb.pb.load_state(state)
                m[RUN + HEAT] = 2
            finish(2 if tier == 3 else 1)
            if tier == 0:
                assert gb.word(RUN + CRED) >= 330
            if tier == 3:
                expect("HEX UNLOCKED", 6)
                assert m[UNLOCKS] == 7 and not m[RUN + QUEST]
                assert m[0, 0xA105] == 7  # battery persists before dismissing Results
            draft()
            if path == EVENT:
                buttons("a")
                expect("TOP 2 VS ENFORCER" if tier == 2 else "BOND", 11)
                buttons("a")
                if tier == 1:
                    assert m[RUN + SABLE] >= 2
            elif path == MARKET:
                expect("BLACK MARKET")
                if tier == 3:
                    expect("SABLE: -25%", 6)
                    assert m[RUN + HEAT] == 1
                    before = gb.word(RUN + CRED)
                    buttons("a")
                    if "IN:" in gb.text(9):
                        buttons("a")
                    assert gb.word(RUN + CRED) == before - 83 and m[RUN + HEAT] == 2
                    buttons("a")
                buttons("b")
            else:
                expect("SAFE HOUSE")
                buttons("up", "a")
                assert not m[RUN + HEAT]
        expect("THE FINAL")
        assert m[RUN + SABLE] == 3 and m[RUN + VANCE] == 0
        m[RUN + HEAT] = 4
        buttons("a")
        expect("ZERO POINT", 2)
        assert 6 in m[gb.SYMBOLS["_race_rival"]:gb.SYMBOLS["_race_rival"] + 3]
        finish()
        draft()
        expect("NIGHTFALL", 2)
        buttons("a")
        expect("OUTLAW DUO", 2)
        buttons("a")
        expect("NEW RUN", 11)
        assert m[SAVE + 6] == 2 and m[SAVE + 8] == 1 and m[SAVE + 11]
        start(2)
        route(EVENT)
        assert m[gb.SYMBOLS["_race_rival"]:gb.SYMBOLS["_race_rival"] + 2] == [0, 1]
    print("PASS: 7 tiers, Elite, drafts, all stops, failed and successful extraction, partner priority")


def checksum(data):
    value = 0x5A
    for b in data:
        value = ((value << 1 | value >> 7) ^ b) & 255
    return value


def saves():
    ram = bytearray(8192)
    ram[:12] = b"TRQ1" + bytes([1, 15, 7, 10, 5, 0, 1, 1])
    ram[12:14] = bytes([15, 5])
    ram[30] = 1
    ram[54] = checksum(ram[:54])
    with boot(ram) as m:
        assert m[SAVE + 4:SAVE + 12] == [3, 3, 0, 10, 5, 0, 1, 1]
        assert gb.word(SAVE + 12) == 1295 and not m[SAVE + 30]
        assert m[SAVE + 62] == 0
        start(1)
        route(None)
        assert m[RUN + VANCE] == 1
        finish()
        buttons("a")
        expect("ELITE:")
        offers = [gb.text(i) for i in (9, 10)]
        ram[256:256 + 64] = bytes(m[0, 0xA100:0xA100 + 64])
    with boot(ram) as m:
        buttons("a")
        expect("ELITE:")
        assert offers == [gb.text(i) for i in (9, 10)]
        assert m[RUN + VANCE] == 1
    print("PASS: legacy migration, persisted Elite reward and deterministic Continue")


def endings():
    with boot() as m:
        start()
        m[RUN + RACE] = 6
        buttons("a")
        finish()
        buttons("a")
        expect("UPGRADE DRAFT")
        state = io.BytesIO()
        gb.pb.save_state(state)
        for driver, vance, sable, heat, label in (
            (0, 0, 1, 3, "CROWN OF ASH"), (1, 1, 0, 4, "MOST WANTED"),
            (1, 2, 0, 5, "CROSSFIRE"), (2, 3, 0, 0, "CROSSFIRE"),
            (2, 2, 2, 4, "RIDE OR DIE"),
        ):
            state.seek(0)
            gb.pb.load_state(state)
            m[RUN] = driver
            m[RUN + VANCE:RUN + SABLE + 1] = [vance, sable]
            m[RUN + HEAT] = heat
            buttons("a")
            if vance and sable:
                expect("WHO RIDES", 3)
                buttons("down", "a")
            expect(label, 2)
    print("PASS: solo Heat boundary, romance and dual-partner choice")


def last_chance():
    with boot() as m:
        start(1)
        m[RUN + RACE] = 6
        m[RUN + VANCE] = 2
        m[RUN + HEAT] = 5
        buttons("a")
        expect("BUSTED!")
        buttons("a", "a")
        expect("GAUNTLET", 12)
        buttons("a")
        gb.pb.tick(60, False)  # countdown
        assert m[gb.CAR + 16] == 64  # Vance partner starting boost
        gb.pb.tick(140, False)
        buttons("start", "select")
        expect("RESULTS")
        assert m[RUN + HEAT] == 3 and m[RUN + 2] == 1
        draft()
        expect("THE FINAL")
        m[RUN + 2] = 2
        buttons("a")
        expect("ZERO POINT", 2)
        finish(2)
        expect("STRIKE THREE", 16)
        draft()
        expect("BUSTED", 2)
        buttons("a")
        assert not m[SAVE + 30] and not m[SAVE + 8]
    print("PASS: Vance boost, Gauntlet retirement, retry and third Strike")


if __name__ == "__main__":
    campaign()
    saves()
    endings()
    last_chance()
