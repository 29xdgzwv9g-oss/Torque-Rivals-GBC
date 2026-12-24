# Art Spec

All art lives in `res/` as PNG files, and those files are the originals. Open one in
Aseprite, change it, export it under the same name, and run `make`.
`tools/check_art.py` looks at every picture first and says what to fix.

## Rules for every PNG

- **Indexed color, same size, same palette order.** In Aseprite: *Sprite > Color Mode > Indexed*.
- **One set of four per 8x8 square.** The Game Boy draws in 8x8 squares (turn on an 8x8 grid).
  The palette is made of sets of four: colors 0-3, 4-7, 8-11 and so on. Each square may use
  only one set. Many sets share a color, such as the dark outline, so a square can look right
  and still mix sets. `python3 tools/check_art.py --fix` sorts that out without changing how it looks.
- On cars and effects, the first color of each set is **see-through**.

### Changing the colors themselves

In these files, changing a palette color in the PNG changes it in the game: `title.png`,
`portraits/`, `backdrops/`, `endings/`, `districts/` (the first two sets) and `tracktiles.png` (the first four sets).
Everywhere else the PNG only shows typical colors, and the real ones are in `src/gfx.c`.
Each of red, green and blue has 32 steps, so use multiples of 8.

### Brand colors

From Bard's logo, banner and postcard files. The feel is blue-black next to light blue, with aged
gold for contrast. No purple or pink.

| Color | Brand file | In the game |
| --- | --- | --- |
| Blue-black | `#0e222d` | 16,32,48 (menus, title); 8,24,32 (outlines, streets) |
| Light blue | `#4fc5d5` | 80,200,216 (logo, neon, boost pads) |
| Aged gold | `#c89b44` | 200,152,64; 248,216,136 where it has to shine |
| Pale blue | `#a5c8d1` | 208,232,240 (text, lighter so it reads on a small screen) |
| Navy, sky ray | `#0e354e`, `#355c71` | 24,56,80; 56,96,112 |

Each district has its own pair, most of them from the banners: docks copper and mint, kabuki crimson,
skyline pale blue and navy, undersink navy and lime, Zero's district black and gold.

## Files

| File | Size | Sets | Layout |
| --- | --- | --- | --- |
| `title.png` | 160x80 | 4 | The title picture, all 200 squares may differ |
| `portraits/NAME.png` | 48x48 | 2 | `vance sable sable_warm hex static zero razor jinx kage blitz`. Set 1: backdrop, outline, hair shade, hair. Set 2: hair, outline, skin shade, skin |
| `districts/NAME.png` | 128x32 | 4 | `docks kabuki skyline undersink zero`: roads and buildings (see below) |
| `tracktiles.png` | 128x16 | 6 | 8 squares of 16x16 that are the same on every track (see below) |
| `cars.png` | 80x96 | 6 | One row per car shape, five angles each (see below) |
| `sprites.png` | 128x32 | 3 | Shots, effects and arrows (see below) |
| `icons.png` | 128x8 | 1 | 14 part icons: blaster, missile, mines, EMP, oil, rail gun; attack, speed, armor; engine, tires, ammo; restock, next race |
| `arms.png` | 240x8 | 1 | The six weapon names in narrow letters, 40 pixels each, for the rivals screen: blaster, missile, mines, EMP, oil, rail gun |
| `ui.png` | 128x8 | 1 | 16 menu pieces: bar full, bar empty, box corner, box top edge, box left edge, cursor, heat flame, X (unused), pip full, pip empty, Cred sign, solid, empty heart, bar half, neon line, heart |
| `font.png` | 128x32 | 1 | 64 letters and signs of 8x8, ASCII 32 to 95. Text is color 3, shadow is color 1 |
| `backdrops/TRACK.png` | 160x56 | 2 | One view per track. The track name is drawn over the top 32 pixels, so keep that part calm |
| `endings/NAME.png` | 160x96 | 6 | `golden taillights ash throne`: one picture per ending. The ending's words play under it |
| `duel/NAME.png` | 48x48 | 1 | The rivals again in only four colors. Not in the game now: duels no longer stop for a picture |

### Cars (`cars.png`)

Rows: coupe (Crossfire, Kage), truck (Brute, Razor), wedge (Stiletto, Sable, Blitz),
hacker car (Volt, Jinx), police car (the Enforcer), Zero's car.
Columns: facing up, then three steps of 22.5 degrees clockwise, then right. The game flips these
for the other 11 directions, so keep each car the same on its left and right, with no light from one side.
Color 1 is outline and tires, 2 the paint, 3 glass and lights. The paint comes from `car_colors` in `src/gfx.c`.

### Effects (`sprites.png`)

Eight boxes of 16x16 on the top row; a pair holds two pictures of 8x16.

| Box | Content |
| --- | --- |
| 0, 1 | Explosion frames |
| 2 | Oil slick |
| 3 | Mine, ammo crate |
| 4 | Blaster shot, missile |
| 5 | Rail shot, hit spark |
| 6 | EMP ring |
| 7 | Rain streak, Lucky Strike star |

Below them, eight 8x8 arrows: N, NE, E, SE, S, SW, W, NW. Leave the 8 rows under each arrow empty.

### Streets (`districts/` and `tracktiles.png`)

Each box is 16x16. A district file holds, left to right:

| Row | Boxes |
| --- | --- |
| Top | Road, cracked road, road marking, water or courtyard, tower A (32x32, two boxes wide), tower B (32x32) |
| Bottom | Neon sign, tree (skyline only), small roof, small roof, lower halves of towers A and B |

The road repeats, so its edges must join up. Keep it quiet: cars and traps have to stand out on it.
Decoration on the road is a hairline crack or pale paint. A dark patch or a round shape reads as an
oil slick or a mine, and a bright one as a pickup, so leave those to the real things.

`tracktiles.png` holds barrier, boost pad, sludge, electric trap, finish line, rough grating,
ammo crate spot and pit lane. These never change between districts, so players learn them once.
On the barrier, boost pad and neon sign, colors 3 and 4 of the set swap back and forth, and on the
electric trap color 3 blinks. The crate spot and the pit lane take their colors from the road and the menu.

## Hardware limits to keep in mind

- **Sprites:** 40 on screen, at most 10 on one horizontal line. Each car uses 2 (8x16 mode).
- **Colors:** 8 background palettes and 8 sprite palettes, 4 colors each (sprite index 0 is transparent).
- **Tiles:** 256 tiles in the shared tile area (see the layout in `src/gfx.h`).

## Music

The game plays hUGEDriver songs. `src/music.c` starts a song and calls
`hUGE_dosound()` from the vblank interrupt through `music_update()`.
Races use two voices (pulse 1 and wave) so channels 2 and 4 stay free for
sound effects. Title, menus, shop, rival/story scenes, and the ending use
all four voices. MIDI sources and SOURCE notes live in `data/music/`.
Convert a MIDI with the standalone tool
https://github.com/29xdgzwv9g-oss/gbc-midi-converter (`--voices 2` or `4`,
`--loop`), place the generated `.c` in `src/songs/`, then set its loop with
`tools/set_loop.py`. The loop points live only in that `.c`; the `.uge` files in
`data/music/` still hold the converter's own loop. Pausing a race freezes the song
and carries on from the same note. In menus, a button sound borrows channel 2 and
then restarts the note it covered.
