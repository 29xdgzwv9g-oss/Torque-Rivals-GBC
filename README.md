# Torque Rivals (Game Boy Color)

A Game Boy Color combat racer set in Neo-Kaido. You are Vance, the new guy.
Ten races stand between you and Zero, the champion nobody has ever passed.
Between you and Zero is Sable, who is faster than you, works for him, and
might like you. Win races, spend your Cred on the car, win her heart, and get
her back.

A season takes about 15–25 minutes. See the [driver's manual](docs/design.md)
for cars, parts, story and endings, the
[design review](docs/design-review.md) for why the game works the way it does,
and the [art spec](docs/art-spec.md) to change the graphics.

## Controls

| Button | Race | Menus |
| --- | --- | --- |
| A | Gas; lift before tight turns | Confirm |
| B | Fire your gun (hold to repeat) | Back; see your car |
| Left/right | Steer | Change car |
| Down | Drop your trap | Move |
| Up | Turbo, when the **T** bar is gold | Move |
| Select | Give up or leave, when paused | On My Car: back to the title |
| Start | Pause and inspect your car | Confirm |

- **Slide boost:** hold a turn at speed. When the sparks turn gold, let go.
  Link slides without touching a wall and each boost gets bigger, up to X4.
- **Lucky Strike:** any shot can crit for double damage, and a near miss can
  curve in and hit. It happens about three times as often during turbo or a slide.
- **Heat:** every car you wreck fills your turbo and adds a flame. At three
  flames the Enforcer comes after you. Wrecking Zero always brings him.

| Car | Gun / drop | Armor | Plays like |
| --- | --- | --- | --- |
| Crossfire | Blaster / mines | 36 | All-rounder. Every hit fills your turbo |
| Brute | Missile / mines | 48 | Tank. Rams cars to wreck them, nothing slows it |
| Stiletto | Blaster / oil | 24 | Fast and fragile. Slides charge almost twice as fast |
| Volt | Rail gun / EMP | 30 | Hacker. Many more Lucky Strikes. Earned from Hex after race 4 |

| Track marking | Effect |
| --- | --- |
| Gold crosses beside the finish | Pit lane: half speed, +5 armor and +2 of each ammo on entry and every half-second |
| Blue crate | +3 of each ammo, turbo +16 |
| Pulsing chevrons | One second at 150% speed |
| Lightning bolt | 2 damage and one second of EMP slow |
| Glossy sludge | Breaks boost, heavy drag and wobble |
| Mesh grating | 20% drag and steering jitter |

## Building

You need [GBDK-2020](https://github.com/gbdk-2020/gbdk-2020/releases) 4.3.0, plus
Python 3 with Pillow (`pip install pillow`), which checks the art during the build.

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
- **Real cartridge:** the ROM is an **MBC5 + RAM + battery** cartridge with a 256KB ROM and
  8KB of save RAM. Almost every modern flash cart supports this. A 512KB, 1MB or 2MB
  cart is plenty.
  - SD-card flash carts (EZ-Flash Junior, Everdrive GB): copy the `.gbc` file to the SD card.
  - Rewritable carts (for example with a GBxCart RW or Joey Jr): write the ROM with
    [FlashGBX](https://github.com/lesserkuma/FlashGBX). If the tool asks, choose MBC5 and
    8KB SRAM with battery, so saves persist.

- **Browser:** `python3 tools/make_site.py` after `make` builds a web page in `build/site`
  that plays the game with a keyboard, a controller or touch buttons. See Web version.

## Project layout

| Path | What it is |
| --- | --- |
| `src/main.c` | Boot, interrupts, and the loop of race, garage, story |
| `src/season.c` | Season setup, results, goals, strikes |
| `src/briefing.c` | The track and rivals screens before each race |
| `src/boards.c` | Leaderboards, lap records, initials, the season tally |
| `src/race.c` | The race: laps, placing, HUD, countdown, pause, the Enforcer |
| `src/physics.c` | Driving, slides, slide-boost chains, surfaces |
| `src/race_ai.c` | Rival and enforcer driving and aiming |
| `src/weapons.c` | Shots, Lucky Strikes, mines, oil, EMP, crates, damage and wrecks |
| `src/rivals.c` | Rival roster and stats |
| `src/track.c`, `src/tracks_a.c`, `src/tracks_b.c` | Track loading, scrolling, and the track maps |
| `src/screens.c` | Title, car select, how to play, options |
| `src/shop.c` | The garage: stock, prices, swaps, car sheet, part names and descriptions |
| `src/story.c` | Story scenes, hearts, bets, and endings |
| `src/save.c` | Battery save |
| `src/music.c`, `src/songs/` | hUGEDriver playback, sound effects, and converted songs |
| `src/gfx.c` | Palettes and graphics loading |
| `res/` | Art (PNG): the originals, ready to edit in Aseprite |
| `tools/check_art.py` | Checks sizes and colors in `res/` during every build; `--fix` repairs what it can |
| `tools/make_tracks.py` | Generates the track maps from simple outlines |
| `tools/crop_midi.py` | Crops a MIDI file to a time range before conversion |
| `web/` | The web version: the page, its controls, and the [binjgb](https://github.com/binji/binjgb) emulator |
| `scores/` | The shared leaderboard for the web version ([how to turn it on](scores/README.md)) |
| `lib/hUGEDriver.o` | hUGEDriver object linked into the ROM |
| `tools/*_test.py`, `tools/gbtest.py` | Headless tests (PyBoy); see Testing |
| `data/music/` | Public-domain MIDI, SOURCE notes, and conversion reports |

## Changing things

- **Art:** edit any PNG in `res/` (keep the size and the color rule in
  `docs/art-spec.md`), then run `make`. It stops and says where if a picture breaks a rule.
- **Tracks:** edit the outlines in `tools/make_tracks.py` and run it, or hand-edit the ASCII
  maps in `src/tracks_a.c` / `src/tracks_b.c` (the legend is at the top of each file).
- **Balance:** edit [data/balance.json](data/balance.json), then run `make`. The
  exporter checks every range and generates `build/gen/balance.h`. Speeds are in
  1/64 pixel per step; times are in steps (30 per second); `luck` odds are out of
  256; rival aggression is out of 128. The numbers most worth playing with:

  | Key | Effect |
  | --- | --- |
  | `ai.speed_step`, `ai.armor_step` | How much rivals level up each race, whatever you buy |
  | `ai.crew_speed`, `ai.plus_speed` | Extra speed for Zero's crew in races 8 and 9, and per New Game + level |
  | `boards.*` | The rivals' scores on a fresh leaderboard: initials, score, race time in seconds, best first |
  | `price.*`, `pay.*` | What the garage charges and what races pay (`pay.act` is added per act when you clear a race) |
  | `duel.*` | The speed both cars gain in a last-lap duel, and what beating the rival pays |
  | `dare.*` | What each dare asks for, pays, and costs when you fail |
  | `car.engine_step` and the other steps | What one tune-up level is worth |
  | `ai.ease_off`, `ai.ease_step` | How much rivals ahead slow down for you, and how fast that mercy fades |
  | `ai.lonely_checks` | How long you can be alone before a rival closes in, in quarter seconds |
  | `ai.fair_delay`, `ai.drop_cooldown` | Pause between shots at you, and between one rival's traps |
  | `ai.enforcer_steps`, `ai.enforcer_armor` | How long the Enforcer hunts, and how tough he is |
  | `luck.base`, `luck.fast`, `luck.pity` | Lucky Strike odds normally, at speed, and the longest dry spell |

- **Story:** edit [data/story.json](data/story.json) and run `make`. Each scene has
  2–3 choices. A choice can change `cred`, `hearts`, take a `mod`, add a `tune`,
  start a `bet`, or set the `prize`; the line under it is written from those
  effects, so the text can never promise something else. Use uppercase, labels up
  to 18 characters. The exporter tells you if a line is too long.
- **Music:** songs are hUGEDriver data in `src/songs/`, played by `src/music.c`.
  Convert public-domain MIDI with
  [gbc-midi-converter](https://github.com/29xdgzwv9g-oss/gbc-midi-converter):
  `python3 convert.py song.mid -o out/song --voices 4 --loop`
  Use `--voices 2` for race music so channels 2 and 4 stay free for effects.
  Then set the loop with `python3 tools/set_loop.py src/songs/song.c --play 0-ROW`;
  the converter leaves a short stumble at the end of every loop. Add `--start ROW`
  to play an opening once and repeat only what follows, as the Zero Point song does.
  Title: Chopin, Revolutionary Étude. Menus and garage: Mozart, K. 331 theme.
  Story: Scriabin, Op. 59 No. 2. Sable: a theme built from Bizet, Habanera. Act 1: Bach, Brandenburg 2. Act 2: Mozart,
  Rondo alla Turca. Act 3: Grieg, Hall of the Mountain King. Zero Point:
  Beethoven, Appassionata. Ending: Minuet in G (Bach/Petzold). Options can fix one race song
  for the whole season. All of it is public-domain music, from public-domain
  Mutopia editions except Sable's theme, which was written by hand; the proof for each piece is in `data/music/*.SOURCE.txt`.

## Manual and box

`make && python3 tools/make_print.py` builds the 20-page manual, the box and its
cartridge tray as PDFs in `build/print/`, plus `box-template.svg` for Illustrator.
Run it again whenever the game changes: prices, course maps and screenshots come
from the current game. The words are in `print/manual.html` and `print/box.html`.
The logo and city in `print/brand/` were taken from Bard's Illustrator files.
It needs `pip install pymupdf` and Chromium. The box size is a best estimate until
a real one is measured; change `BOX` at the top of the script.

## Web version

```bash
make && python3 tools/make_site.py
python3 -m http.server -d build/site      # then open http://localhost:8000
                                          # or double-click build/torquerivals.html, the same page in one file
node tools/web_test.mjs                   # needs Node 22 and Playwright
```

The page reads new records out of the cartridge's battery memory and shows them beside the
game, in each player's own browser. If `web/config.js` names a score server, it sends them
there too, never the rivals' made-up scores. Once GitHub Pages is on (Settings > Pages >
Source: GitHub Actions), every change to main publishes the page by itself
(`.github/workflows/pages.yml`).

## Testing

The test scripts use [PyBoy](https://github.com/Baekalfen/PyBoy) (`pip install pyboy pillow`).

```bash
# Normal ROM. Add a name to run one check, e.g. "race_test.py lucky"
python3 tools/race_test.py      # driving, music, Lucky Strike, oil, Enforcer, rivals
python3 tools/season_test.py    # garage, strikes, story, bets, dares, endings, New Game +, saves, leaderboards

# Scripted input with screenshots in build/shots/
python3 tools/play_test.py "wait 150;press a;wait 40;shot title"

# The game plays itself: every course both ways, then whole seasons
make clean && make EXTRA_CFLAGS=-DAUTOPILOT
python3 tools/race_test.py --drive
python3 tools/run_test.py 1 2 3         # three seeds; add --plus1 to --plus3 for New Game +
make clean && make              # rebuild the normal ROM afterwards
```

Building with `EXTRA_CFLAGS=-DPROF` also records how many scanlines each part of the race
loop takes, in the `prof_t` array (useful when tuning performance; races run at a fixed
30 frames per second).
