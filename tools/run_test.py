"""Plays a whole run headless on an AUTOPILOT build and logs every screen.

    make clean && make EXTRA_CFLAGS=-DAUTOPILOT
    python3 tools/run_test.py [max_minutes] [seed]

Menus are advanced by pressing A (with a random menu choice now and then).
A screenshot of each new screen is saved to build/run/.
"""
import io
import os
import random
import sys
from pathlib import Path

from pyboy import PyBoy

ROM = "build/torquerivals.gbc"
OUT = "build/run"


def main():
    minutes = float(sys.argv[1]) if len(sys.argv) > 1 else 20
    random.seed(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
    os.makedirs(OUT, exist_ok=True)
    noi = {}
    for line in open("build/torquerivals.noi"):
        p = line.split()
        if len(p) == 3 and p[0] == "DEF":
            noi[p[1]] = int(p[2], 16)
    pb = PyBoy(io.BytesIO(Path(ROM).read_bytes()), window="null", cgb=True)
    pb.set_emulation_speed(0)
    mem = pb.memory
    hud = noi["_hud_split"]
    run = noi["_run"]

    def press(b, hold=4):
        pb.button_press(b)
        pb.tick(hold)
        pb.button_release(b)
        pb.tick(4)

    pb.tick(150)
    frames = 0
    shot_n = 0
    last_race = -1
    in_race = False
    while frames < minutes * 3600:
        if mem[hud]:
            if not in_race:
                in_race = True
                pb.screen.image.save(f"{OUT}/{shot_n:03d}_race_start.png")
                shot_n += 1
            pb.tick(60)
            frames += 60
            continue
        if in_race:
            in_race = False
        race = mem[run + 1]
        if race != last_race:
            print(f"frame {frames}: race {race} cred {mem[run+4] | (mem[run+5] << 8)} "
                  f"strikes {mem[run+2]} heat {mem[run+3]}")
            last_race = race
        pb.tick(20)
        pb.screen.image.save(f"{OUT}/{shot_n:03d}.png")
        shot_n += 1
        title = "".join(chr(t + 32) for t in mem[0, 0x9800:0x9814])
        if "BLACK MARKET" in title:
            press("b")
            frames += 28
            continue
        r = random.random()
        if r < 0.15:
            press("down")
        elif r < 0.2:
            press("up")
        press("a")
        frames += 40
        if shot_n > 900:
            break
    print("done", frames, "frames,", shot_n, "shots")
    pb.stop(save=False)


if __name__ == "__main__":
    main()
