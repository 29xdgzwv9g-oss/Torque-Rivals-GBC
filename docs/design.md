# Torque Rivals: Game Design Document

A top-down cyberpunk combat racer with roguelike runs, for Game Boy Color.
Inspired by Crash 'N Burn (3DO), set in the anime-styled city of **Neo-Kaido**.

## Essential experience (Lens #1)

> Scrappy underdog tearing through neon streets, trading missiles with rivals,
> and gambling on illegal upgrades that might win the race or get you busted.

## The three loops

| Loop | Length | What the player does |
| --- | --- | --- |
| Moment to moment | seconds | Steer, drift, boost, grab ammo crates, fire, dodge mines and enforcers |
| Race | about 1 to 2 minutes | 3 laps against 3 rivals; finish place + wrecks you caused = Cred |
| Run | about 30 to 45 minutes | 9 races across 4 districts plus the final; shop, gamble, make story choices |

Between races the player goes through: **hub, story event, race, results, (Bust), garage, (black market)**.

### Lenses used

- **Toy:** driving and shooting must be fun with no goals at all. Cars drift, boost pads launch you, and walls bounce you instead of stopping you.
- **Meaningful Choices / Triangularity:** every shop and event offers a safe small option and a risky big one.
- **Risk and Reward:** black market items are strong, but each purchase raises Heat.
- **Skill vs Chance:** races are skill; shop offers and events are random each run.
- **Simplicity:** depth lives in text and menus between races, which are cheap to build.

## Controls

| Button | Action |
| --- | --- |
| A | Accelerate |
| B | Fire weapon |
| Down | Brake / reverse. Hold Down while turning at speed to **drift** |
| Up | Boost (uses half of the boost meter) |
| Left / Right | Steer |
| Select | Swap weapon (Hex only) |
| Start | Pause (Select while paused retires from the race) |

## A run

- **9 races:** districts Neon Docks, Kabuki Row, Skyline Arcology and The Undersink (2 races each), then **Zero Point**, the final against the champion ZERO.
- Finish **3rd or better**. Finishing 4th (or retiring) is a **strike**. Three strikes end the run.
- In the final you must finish **1st** to win the run. Losing costs a strike, and you race the final again.
- **Cred** per race: 1st 120, 2nd 80, 3rd 50, 4th 10, plus 15 per rival wrecked (50 for an enforcer). Each time you get wrecked, repairs cost 10.
- Upgrades last for one run. Unlocks and records are saved to the cartridge.

## Drivers

| Driver | Speed | Armor | Handling | Ammo | Weapon | Passive | Unlock |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Kaito | 3 | 3 | 3 | 3 | Blaster | +10% Cred | Start |
| Rin | 5 | 1 | 4 | 2 | Oil Slick | Drifting charges boost | Start |
| Tetsu | 2 | 5 | 2 | 3 | Mines | Ramming damages rivals | Win a run |
| Hex | 3 | 2 | 3 | 4 | EMP + Blaster | Two weapon slots, +1 ammo per crate | Smuggle Hex out (story choice) |

## Weapons (one slot; Hex has two)

| Weapon | Behavior |
| --- | --- |
| Blaster | Fast forward shot, 2 damage |
| Homing Missile | Slower shot that steers toward the nearest rival ahead, 4 damage |
| Mines | Dropped behind you, last 10 seconds, 4 damage |
| EMP Pulse | Hits everyone nearby: 1 damage, no boost and slower for 2 seconds |
| Oil Slick | Dropped behind; rivals who touch it spin out |
| Rail Gun | Very fast shot that pierces through cars, 5 damage (black market only) |

Ammo crates on the track refill ammo (+3) and some boost.

## Mods (3 slots)

Common mods, sold in the garage:

| Mod | Effect |
| --- | --- |
| Scrap Magnet | Wrecking a rival repairs 4 armor |
| Overclock | Hitting a rival refills boost |
| Ricochet | Your shots bounce off walls |
| Ghost Plating | The first hit each lap is ignored |
| Jammer | Homing missiles can't lock on to you |
| Nitro Tank | Bigger boost meter |
| Ammo Magnet | Crates give double ammo |
| Spike Ram | Ramming damages rivals |
| Leech Rounds | Hitting a rival repairs 1 armor |
| Slipstream | Driving close behind a car charges boost |
| Auto-Repair | Repair 3 armor every lap |
| Bounty Chip | +50% Cred for wrecks |

Black market mods are powerful but each has a **curse**:

| Mod | Upside | Curse |
| --- | --- | --- |
| Glass Cannon | Double weapon damage | You take double damage |
| Overdrive Core | Much higher top speed | No brakes |
| Blood Money | Double race Cred | +1 Heat every race |
| Phantom Drive | Pass through cars, missiles can't lock on | -3 max armor |

Chassis upgrades (garage, 3 levels each): **Engine** (top speed), **Plating** (armor), **Tires** (handling), **Ammo Rack** (max ammo). The garage also sells **Pit Insurance**, which removes one strike.

## Black market and Heat

- After most races, the fixer **Static** offers 3 random deals: black market mods, the Rail Gun, and discounted common mods.
- Each purchase adds **+1 Heat** (0 to 5).
- Before each race there is a **Heat x 18%** chance that a **Kurogane enforcer** joins and hunts you. Wrecking it pays 50 Cred and lowers Heat by 1.
- At **Heat 5** you are **busted**. Choose one:
  - **Pay the fine:** 150 Cred, Heat drops to 2.
  - **Give up a mod:** lose a random mod, Heat drops to 2.
  - **Run the gauntlet:** an armored enforcer hunts you next race. Finish 1st or 2nd and Heat resets to 0 and you earn 100 Cred. Otherwise you take a strike and Heat drops to 3.
  - **Call Director Sato** (only if Kurogane standing is 3 or more): Heat drops to 1, Kurogane standing -2.

## Factions and story

Three factions, each with standing from -5 to +5:

| Faction | Who | At +3 or more |
| --- | --- | --- |
| Chrome Jackals | Street gang led by Mama Kuro | Black market 25% cheaper |
| Kurogane Corp | Megacorp, Director Sato, runs the enforcers | Garage 20% cheaper; can call Sato when busted |
| Ghostwire | Netrunner collective, Echo | Half of black market buys add no Heat |

- Your highest-standing faction (at +2 or more) sponsors you: **+15 Cred per race**.
- Story events (one before each race) are short scenes with a portrait and 2 to 3 choices. They change Cred, Heat, standing, and sometimes give mods or unlock Hex.
- The faction with the highest standing at the end decides which of the **3 endings** you get.

## Rivals

| Rival | Weapon | Style |
| --- | --- | --- |
| VIPER | Missile | Aggressive |
| NOVA | Blaster | Fast |
| RAZOR | Mines | Blocker |
| JINX | Oil | Trickster |
| KAGE | Rail | Sniper |
| BLITZ | EMP | Brawler |
| ZERO | Rail | The champion, final race only |

Rivals get faster as the run goes on, and use rubber-banding so races stay close.

## Unlocks (saved)

- **Tetsu:** win a run.
- **Hex:** choose to smuggle Hex out in the Skyline event "Echo's Request".
- **Hard mode:** win a run. Rivals are faster and fire more, but Cred is +50%.
- **Veteran:** after your first win, every run starts with +100 Cred.
- Records: runs played and won, endings seen, and your best lap on each track.

## Tracks

| # | District | Track |
| --- | --- | --- |
| 0 | Neon Docks | Harbor Loop |
| 1 | Neon Docks | Container Maze |
| 2 | Kabuki Row | Lantern Alley |
| 3 | Kabuki Row | Red Gate Run |
| 4 | Skyline Arcology | Arcology Ring |
| 5 | Skyline Arcology | Glass Highway |
| 6 | The Undersink | Sludge Works |
| 7 | The Undersink | Rust Spiral |
| 8 | Zero Point | Zero Point |

Track surfaces: road, walls, boost pads, sludge (slow), rough grating (a bit slow), electric hazards (damage), and the finish line.
Tracks are ASCII maps in `src/tracks_a.c` and `src/tracks_b.c` (see `tools/make_tracks.py`).
