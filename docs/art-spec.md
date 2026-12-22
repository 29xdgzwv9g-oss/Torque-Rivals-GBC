# Art Spec: replacing the placeholder art

All art lives in `res/` as PNG files. `make` converts them with GBDK's `png2asset`,
so **replacing a PNG with your own drawing (same size, same layout) is all you need to do**.
No code changes are required.

## Rules for every PNG

- **Indexed color with exactly 4 palette entries** (Aseprite: *Sprite > Color Mode > Indexed*,
  and keep a 4-color palette). LibreSprite works the same way.
- Index order matters, the colors you see in the file do not. The game assigns the real colors
  with Game Boy Color palettes in `src/gfx.c`:

  | Index | Use |
  | --- | --- |
  | 0 | Background. **Transparent** on sprites |
  | 1 | Dark: outlines, shadows |
  | 2 | Main color: car body, hair, roof |
  | 3 | Brightest: highlights, glass, skin, neon |

- Draw on an **8x8 grid**. The Game Boy builds everything from 8x8 tiles.
- To change *colors*, edit the palette tables in `src/gfx.c` (each color is `RGB8(r, g, b)`).

## Files

| File | Size | Layout |
| --- | --- | --- |
| `res/font.png` | 128x32 | 16x4 grid of 8x8 glyphs, ASCII 32 (space) to 95 (`_`). Text = index 3, shadow = index 1 |
| `res/ui.png` | 128x8 | 16 UI tiles: bar full, bar empty, box corner (top-left), box top edge, box left edge, cursor, heat flame, X (unused), pip full, pip empty, Cred sign, solid, empty heart, bar half, neon line, heart |
| `res/icons.png` | 128x8 | 14 part icons: blaster, missile, mines, EMP, oil, rail gun; attack, speed, armor; engine, tires, ammo; restock, next race. Drawn in one color plus a shade (index 3 and 2) |
| `res/sprites.png` | 128x48 | 8x3 grid of 16x16 cells (see below) |
| `res/tracktiles.png` | 128x32 | 8x2 grid of 16x16 track metatiles (see below) |
| `res/title.png` | 160x48 | Title logo. Max 136 unique 8x8 tiles; repeated tiles are free |
| `res/portraits/*.png` | 48x48 | Active portraits: `vance sable hex static zero` (listed in Makefile) |

### Sprite cells (`res/sprites.png`)

Cells are numbered left to right, top to bottom, 8 per row.

| Cell | Content |
| --- | --- |
| 0-4 | Player and rival car (the Brute uses 5-9) facing N, NNE, NE, ENE, E (each 22.5 degrees clockwise). The other 11 directions are made by flipping |
| 5-9 | Heavy car, same five angles: the Enforcer and the player's Brute |
| 10, 11 | Explosion frames |
| 12 | Oil slick |
| 13 | Left half: mine (8x16). Right half: ammo crate (8x16) |
| 14 | Left half: blaster shot. Right half: homing missile |
| 15 | Left half: rail shot. Right half: hit spark |
| 16 | EMP ring |
| 17 | Left half: rain streak. Right half: Lucky Strike star |
| 18–21 | Navigation arrows N, NE, E, SE, S, SW, W, NW in pairs. Each 8×8 arrow sits above 8 transparent rows in an 8×16 sprite. |

Cars point **up** in cell 0. Keep cars inside the 16x16 cell with a 1px margin.
Rival car colors come from the palette, so one set of car drawings serves every racer.

### Track metatiles (`res/tracktiles.png`)

Each metatile is 16x16 (2x2 tiles). The palette slot is fixed per metatile:

| # | Metatile | Surface | Palette slot |
| --- | --- | --- | --- |
| 0 | Road | road | road |
| 1 | Road with manhole | road | road |
| 2 | Rooftop | wall | wall |
| 3 | Building windows | wall | wall |
| 4 | Neon barrier | wall | neon |
| 5 | Boost pad | boost | neon |
| 6 | Sludge | slow | sludge |
| 7 | Electric hazard | damage | hazard |
| 8 | Finish line | road | finish |
| 9 | Rough grating | a bit slow | sludge |
| 10 | Crate spot | road | road |
| 11 | Road with neon stud | road | road |
| 12 | Water / void | wall | hazard |
| 13 | Rooftop neon sign | wall | neon |
| 14 | Planter / tree | wall | sludge |
| 15 | Service cross and checker strips | pit lane | gold (7) |

The Dark Deco palette uses midnight grounds, slate architecture, ice type and
aged gold highlights. Districts vary the wall palette but keep the gameplay
signals consistent. Gold marks pit service, selections and a ready boost bar.
In races the HUD borrows palette 7 from the pit, without allocating sprites.

### Portraits

48x48 pixels = 6x6 tiles, **one 4-color palette per portrait**:
index 0 background, 1 outlines, 2 hair/accent, 3 skin/highlights.
Anime style reads best with big eyes (index 1 with an index 3 highlight) and bold hair shapes.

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
