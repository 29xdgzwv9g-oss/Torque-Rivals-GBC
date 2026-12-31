# Setup

GBDK-2020 4.3.0 is needed to build, PyBoy and Pillow to test. If they are missing, unpack GBDK outside the repo:

```bash
curl -sL https://github.com/gbdk-2020/gbdk-2020/releases/download/4.3.0/gbdk-linux64.tar.gz | tar xz -C /opt
pip install pyboy pillow
```

# Build and check

- Build: `make` (add `GBDK_HOME=<path>/gbdk/`, with the trailing slash, if GBDK is not in `/opt`)
- Check, after building: `python3 tools/season_test.py` and `python3 tools/race_test.py`. They take under 30 seconds each and can run at the same time.
- One check: add its name, for example `python3 tools/season_test.py garage`
- See a screen: `python3 tools/play_test.py "wait 150;press a;wait 40;shot title"` saves to `build/shots/`. Look at the picture after changing anything the player sees; the checks cover text and rules, not looks.

# Gotchas

- `make` does not notice a change of `EXTRA_CFLAGS`. Run `make clean` before and after an `AUTOPILOT` or `PROF` build, or the next checks run on the wrong ROM.
- The PNGs in `res/` are the originals: edit them directly. Bard also edits them in Aseprite, so look at a file's history before redrawing it. `make` stops on a bad picture; `python3 tools/check_art.py --fix` repairs mixed color sets and RGB exports. Layout and color rules: `docs/art-spec.md`.
- `tools/gbtest.py` holds a hand-copied layout of the structs in `src/common.h` and `src/race.h`. Update it when a struct changes.
- Changing `SaveData` or `RunState` changes the battery save. Give the new layout its own version and slot in `src/save.c`, and keep old saves loading.
- The leaderboards are a separate save block (`Boards` in `src/boards.h`, at 0xB000) with their own version, so a new `SaveData` leaves them alone.
- `web/boards.js` reads the leaderboards out of the battery save by hand-copied layout, and `scores/src/index.js` numbers the boards the same way. A change to `Boards`, the tracks or the board list has to reach both. Check with `python3 tools/make_site.py && NODE_PATH=$(npm root -g) node tools/web_test.mjs` after `make`.
- The game is meant to end up on a real cartridge, and so far it has only been tested in an emulator. Do not describe anything as working on hardware.
