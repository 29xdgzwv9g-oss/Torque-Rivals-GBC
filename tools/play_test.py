#!/usr/bin/env python3
"""Run the ROM headlessly in PyBoy with a scripted list of inputs and save screenshots.

Usage: python3 tools/play_test.py SCRIPT [--rom build/torquerivals.gbc] [--out build/shots]

SCRIPT is a text file (or inline string with ';' separators) of commands:
    wait N            run N frames
    press BTN [N]     hold a button (a b start select up down left right) for N frames (default 4)
    hold BTN...       hold buttons until release
    release BTN...    release buttons
    shot NAME         save a screenshot NAME.png
    gif START|STOP    record frames (every 2nd) into NAME.gif when stopped: gif STOP NAME
"""
import argparse
import os
import sys

from pyboy import PyBoy


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("script")
    ap.add_argument("--rom", default="build/torquerivals.gbc")
    ap.add_argument("--out", default="build/shots")
    ap.add_argument("--scale", type=int, default=3)
    args = ap.parse_args()

    if os.path.exists(args.script):
        lines = open(args.script).read().splitlines()
    else:
        lines = args.script.split(";")
    os.makedirs(args.out, exist_ok=True)

    pb = PyBoy(args.rom, window="null", cgb=True, sound_emulated=False)
    pb.set_emulation_speed(0)
    frames = []
    recording = False
    held = set()

    def tick(n):
        for i in range(n):
            pb.tick(1, True)
            if recording and pb.frame_count % 2 == 0:
                frames.append(pb.screen.image.copy())

    for raw in lines:
        line = raw.split("#")[0].strip()
        if not line:
            continue
        parts = line.split()
        cmd = parts[0]
        if cmd == "wait":
            tick(int(parts[1]))
        elif cmd == "press":
            btn = parts[1]
            n = int(parts[2]) if len(parts) > 2 else 4
            pb.button_press(btn)
            tick(n)
            pb.button_release(btn)
            tick(2)
        elif cmd == "hold":
            for b in parts[1:]:
                pb.button_press(b)
                held.add(b)
        elif cmd == "release":
            for b in parts[1:]:
                pb.button_release(b)
                held.discard(b)
        elif cmd == "shot":
            img = pb.screen.image.copy()
            img = img.resize((160 * args.scale, 144 * args.scale), 0)
            path = os.path.join(args.out, parts[1] + ".png")
            img.save(path)
            print("shot", path)
        elif cmd == "gif":
            if parts[1].upper() == "START":
                frames = []
                recording = True
            else:
                recording = False
                path = os.path.join(args.out, parts[2] + ".gif")
                big = [f.resize((320, 288), 0) for f in frames]
                if big:
                    big[0].save(path, save_all=True, append_images=big[1:], duration=33, loop=0)
                print("gif", path, len(frames))
        else:
            print("unknown command", cmd, file=sys.stderr)
    pb.stop(save=False)


if __name__ == "__main__":
    main()
