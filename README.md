# Torque Rivals (Game Boy Color)

A top-down combat racer for the Game Boy Color, inspired by Crash 'N Burn and set in the
anime cyberpunk city of Neo-Kaido. Each run is 9 races. You pick a driver, race and fight
three rivals, spend Cred on upgrades, deal with a shady black market, make story choices
for three factions, and try to beat the champion ZERO at Zero Point.

- 4 drivers with different strengths (2 unlocked from the start, 2 to unlock)
- 6 weapons, 12 garage mods and 4 cursed black-market mods
- Heat meter: black-market deals can get you hunted by Kurogane enforcers or busted
- 11 story events, 3 factions, 3 endings
- 9 tracks across 5 districts
- Battery save: records, unlocks, settings and your current run

The [original manual](docs/design.md) covers run progression and story. The controls and
balance below supersede its v1 racing sections; the [v2 design](docs/torque_rivals_gbc_gdd_v2.md)
also describes future work. Art specs, for replacing the
generated placeholder art with your own, are in [docs/art-spec.md](docs/art-spec.md).

## Controls

| Button | Race | Menus |
| --- | --- | --- |
| A | Hold for gas; lift before tight turns | Confirm |
| B | Fire front weapon (hold to repeat) | Back |
| D-pad left/right | Steer | Move |
| D-pad down | Tap to deploy rear gadget | Move |
| D-pad up | Spend 32 boost for a turbo burst | Move |
| Select | Retire when paused | Toggle hard mode on the driver screen (once unlocked) |
| Start | Pause, inspect loadout, resume | Confirm (warnings require A) |

Hold a turn above 75% speed for about two-thirds of a second. When the skid
sparks turn gold, straighten out for a mini-turbo. Wall hits break the chain.
The arrow points at your next checkpoint. The HUD shows lap, place, ammo for
**B** and **D**own, Heat, armor and boost.

| Driver | Front | Rear | Starting armor |
| --- | --- | --- | --- |
| Kaito | Blaster | Oil Slick | 20 |
| Rin | Blaster | Oil Slick | 16 |
| Tetsu | Missile | Mines | 24 |
| Hex | Rail Gun | EMP Pulse | 18 |

Front and rear purchases replace only the matching slot. On Continue, a v1 run
keeps its equipment where possible and fills missing slots from driver defaults.
ENG, ARM, TIR and RCK are engine, plating, tires and ammo rack levels (0–3).
On a fourth mod, compare the incoming and outgoing effects with Up/Down,
then press A to replace or B to cancel (story gifts convert to salvage).

| Track marking | Effect |
| --- | --- |
| Gold crosses beside the finish | Pit lane: half speed, +3 armor and +2 to each ammo pool on entry and every half-second |
| Blue crate | Both ammo pools +3 (Hex gets 2 extra), boost +16 |
| Pulsing chevrons | One second at 150% speed |
| Lightning bolt | 2 damage and one second of EMP slow |
| Glossy sludge | Breaks boost, heavy drag and wobble |
| Mesh grating | 20% drag and steering jitter |

## Building

You need [GBDK-2020](https://github.com/gbdk-2020/gbdk-2020/releases) 4.3.0, plus
Python 3 (standard library only). Pillow is needed only to regenerate art.

```bash
# Linux/macOS: unpack GBDK to /opt/gbdk, or point GBDK_HOME at it (keep the trailing slash)
make                          # builds build/torquerivals.gbc
make GBDK_HOME=~/gbdk/        # if GBDK lives somewhere else
```

On Windows, the easiest route is WSL (Ubuntu) and the same commands.

Every push to GitHub is also built by GitHub Actions (`.github/workflows/build.yml`).
The ROM is attached to each run as an artifact named `torquerivals-gbc`.

## Playing

- **Emulator:** open `build/torquerivals.gbc` in an accurate Game Boy Color emulator
  such as [SameBoy](https://sameboy.github.io/), [Emulicious](https://emulicious.net/) or
  [mGBA](https://mgba.io/). The game is Game Boy Color only.
- **Real cartridge:** the ROM is an **MBC5 + RAM + battery** cartridge with a 128KB ROM and
  8KB of save RAM. Almost every modern flash cart supports this. A 512KB, 1MB or 2MB
  cart is plenty.
  - SD-card flash carts (EZ-Flash Junior, Everdrive GB): copy the `.gbc` file to the SD card.
  - Rewritable carts (for example with a GBxCart RW or Joey Jr): write the ROM with
    [FlashGBX](https://github.com/lesserkuma/FlashGBX). If the tool asks, choose MBC5 and
    8KB SRAM with battery, so saves persist.

## Project layout

| Path | What it is |
| --- | --- |
| `src/main.c` | Boot, interrupts, and the run loop (hub, story, race, results, shops) |
| `src/race.c` | The race: physics, laps, placing, HUD, countdown, pause |
| `src/race_ai.c` | Rival and enforcer driving and aiming |
| `src/weapons.c` | Shots, mines, oil, EMP, ammo crates, damage and wrecks |
| `src/rivals.c` | Rival roster and stats |
| `src/track.c`, `src/tracks_a.c`, `src/tracks_b.c` | Track loading, scrolling, and the track maps |
| `src/screens.c` | Title, driver select, hub, race intro, results, records, options |
| `src/shop.c` | Garage, black market, and bust screens; mod and weapon names |
| `src/story.c` | Story intro, events, finale, and endings |
| `src/save.c` | Battery save |
| `src/music.c` | Music and sound effects |
| `src/gfx.c` | Palettes and graphics loading |
| `res/` | Art (PNG). Placeholder art is generated by `tools/gen_art.py` |
| `tools/make_tracks.py` | Generates the track maps from simple outlines |
| `tools/play_test.py`, `tools/run_test.py` | Headless test scripts (PyBoy) |

## Changing things

- **Art:** replace any PNG in `res/` (keep the same size and the 4-color rule in
  `docs/art-spec.md`), then run `make`. Running `tools/gen_art.py` again overwrites
  `res/` with the placeholder art.
- **Tracks:** edit the outlines in `tools/make_tracks.py` and run it, or hand-edit the ASCII
  maps in `src/tracks_a.c` / `src/tracks_b.c` (the legend is at the top of each file).
- **Balance:** edit [data/balance.json](data/balance.json), then run `make`. The
  exporter validates stat ranges and slot types and generates `build/gen/balance.h`.
  Keep the existing keys. Driver ratings are 1–5; base speed, rival speed and
  upgrade steps are in 1/64 pixel per simulation step. Player top speed is
  `base_speed + speed × speed_step + engine level × engine_step` (plus Overdrive).
  Armor and ammo use the same base + rating × step + upgrade model. Rival armor
  and speed are starting values before race scaling; aggression is the chance
  out of 128 to look for a shot on alternating steps. Cooldowns, spin, drift
  and reload use 30 steps/second. Prices are Cred before faction discounts.
  Rerun `make` after any edit; no art or map regeneration is needed.
- **Music:** the songs are note tables in `src/music.c`. See `docs/art-spec.md` for how to
  switch to hUGEDriver if you want to compose in hUGETracker.

## Testing

The test scripts use [PyBoy](https://github.com/Baekalfen/PyBoy) (`pip install pyboy pillow`).

```bash
# Normal ROM: check controls, progression, pit, pause and mod replacement
python3 tools/phase1_test.py

# Scripted input with screenshots in build/shots/
python3 tools/play_test.py "wait 150;press a;wait 40;shot title"

# Whole-run soak test: the AI drives your car and menus are clicked through.
make clean && make EXTRA_CFLAGS=-DAUTOPILOT
python3 tools/phase1_test.py --autopilot  # nine independent five-car races
python3 tools/run_test.py 30        # minutes of game time; screenshots in build/run/
make clean && make                  # rebuild the normal ROM afterwards
```

Building with `EXTRA_CFLAGS=-DPROF` also records how many scanlines each part of the race
loop takes, in the `prof_t` array (useful when tuning performance; races run at a fixed
30 frames per second).
