# Torque Rivals (Game Boy Color) — Game Design Document (v2.0)

> Archived direction, not the shipping rules. The [driver’s manual](design.md)
> supersedes this proposal, including its roster, progression and endings.

**Platform:** Game Boy Color (GBDK-2020 C, MBC5 + 8KB Battery SRAM, 128KB–1MB ROM)  
**Genre:** Top-Down Vehicular Combat Roguelike Racer  
**Inspirations:** *Crash 'N Burn* (3DO), *Metropolis* (1927), 90s Cel-Shaded Anime, *F-Zero* / *Micro Machines*  
**Design Framework:** Jesse Schell's *The Art of Game Design: A Book of Lenses*

---

## 1. Core Identity, Tone & Player Psychology

### Essential Experience (Schell Lens #1)
You are a cocky, high-stakes street-combat driver tearing through a sunlit-and-rain-slicked Art Deco megacity—trading sustained gunfire and sharp banter with dangerous, stylish rivals, gambling on illegal mods, and deciding who you'll ride with and who you'll bury.

### Target Audience (Lens of the Player)
Built for younger men who love anime, gaming, action, sexiness, and aggressive driving (Tectone / Asmongold audience energy). Every system is tuned to spark:
- **High-Ego Skill Expression:** Feathering throttle into tight corners, chaining natural drifts into turbo exits, making clutch pit stops, and styling on aggressive rivals.
- **Streamer-Worthy Greed vs. Survival:** Black-market cursed mods (*Glass Cannon*, *Overdrive Core*) and rising Heat create tense, readable gambles.
- **Personality & Heat Over Spreadsheets:** Memorable, flirtatious, and volatile anime rivals—not generic corporate faction meters.

### Worldbuilding & Visual Direction
- **Setting:** An optimistic, fantasy-leaning anime megacity blending **New York City, Los Angeles, Seattle, and Tokyo** into distinct architectural districts—towering Art Deco obsidian monoliths, coastal rain-slicked docks, neon-lit canyons, and elevated glass highways.
- **Palette & Aesthetic:** 1920s Art Deco minimalism fused with 90s cel-shaded anime ink work. Signature colors in `src/gfx.c`: **midnight blue-black**, **dusty slate blue**, **pale ice blue**, and **aged gold** (replacing the v1 prototype's generic bright neon-pink template).
- **Factions as Worldbuilding Only:** Megacity factions exist as **diegetic flavor** (logos, district signage, posters, and rival affiliations mentioned in dialogue) to make the world feel deep—**never** as extra numerical faction meters the player has to track.

---

## 2. Core Gameplay Loop & Pacing

Three nested loops keep tension high from second to second and run to run:

| Loop | Duration | Core Player Decisions |
| --- | --- | --- |
| **Moment-to-Moment** | 2–5 seconds | Feather throttle into corners, trigger natural drift-boosts, grab off-line ammo crates, dodge incoming fire, fire Front Gun, drop Rear Gadget |
| **Single Race** | 1.5–2.5 minutes | 3–4 laps (tuned per track) against a tight 3-rival combat pack; manage Armor vs. Pit Lane risk; chase wreck bounties and active quest objectives |
| **Roguelike Run** | 20–30 minutes | 7 races (3 Districts × 2 Races + Zero Point Finale); choose branching contracts, build mod synergies, manage Heat & Rivalries, unlock endings |

### Fixing Action Density, Speed & Difficulty (Lessons from v1 Playtesting)
Playtesting v1 revealed that races felt too slow even at maxed stats, cars died too fast (2-shot kills), and pulling ahead left the player driving alone on an empty track. v2 solves this with four linked tuning pillars:

1. **Higher Top Speed & Real Corner Risk:** Increase base and upgraded top speeds significantly so holding gas (`A`) nonstop through hairpins causes you to wash wide into walls or hazards. As you upgrade your Engine, you *must* feather `A` or execute clean drifts to stay fast.
2. **Tight Pack Rubber-Banding:** Strengthen rival catch-up rubber-banding so rivals stay within striking distance instead of vanishing a half-lap behind. Rivals also target *each other* when bunched up, keeping the screen alive with tracer fire, sparks, and collisions.
3. **2× Armor Pools & Sustained Dogfights:** Roughly double car armor (16–24 HP range instead of 6–12), cut weapon cooldowns, and raise AI firing aggression 3×–4× from Race 1 onward. Instead of 2-shotting a rival and driving alone, players stay locked in constant, chaotic vehicular firefights.
4. **Visceral Combat "Juice" (Lens of Pleasure):**
   - **Screen Shake:** 4–6 frames of `SCX`/`SCY` jitter on heavy hits, electric hazards, and wrecks.
   - **Hitstop:** 2–3 frame impact freeze when wrecking a rival.
   - **HUD Kill Callouts:** Brief top-bar banner on takedowns (e.g., `WRECKED CROSSFIRE! +30`).

---

## 3. Controls, Driving Feel & Navigation (2-Button GBC Mastery)

v1's single-weapon limit left mine/oil drivers unable to shoot cars ahead, and its manual drift (`Down + Turn`) only slowed the player down. v2 embraces the Game Boy Color's layout using **Lens of Elegance**:

| Button | In-Race Action | Design Purpose |
| --- | --- | --- |
| **A (Hold)** | **Accelerate (Gas)** | Release/feather before sharp corners to slow down naturally—no dedicated brake button required |
| **B** | **Fire Front Weapon** | Every car *always* has a forward-firing gun so you are never helpless chasing rivals |
| **D-pad Left / Right** | **Steer** | Responsive 16-direction handling; turning hard at high speed triggers **Natural Drift** |
| **D-pad Down** | **Fire Rear / Tactical Gadget** | Instant mine, oil slick, EMP, or smoke drop—intuitive because *Down = behind you* |
| **D-pad Up** *(or Drift Exit)* | **Turbo Boost** | Manual burst when meter is ready *(playtest option: double-tap `A` or auto-boost on drift exit)* |
| **Start** | **Pause / View Loadout** | Pause menu displays equipped Front Gun, Rear Gadget, Armor, and all 3 Mod descriptions |

### Natural High-Speed Drift (Rewarding, Never Punishing)
- Turning sharply while above **75% top speed** automatically kicks the car's tail out into a drift (reduced lateral grip, tighter turn radius, visual spark/skid indicator, minimal speed loss).
- Holding a clean drift for ~0.7 seconds without hitting a wall charges a **Mini-Turbo burst** that fires automatically when you straighten out of the corner—rewarding aggressive, stylish driving.

### Navigation & Respawn Clarity
- **Directional Arrow Sprite:** A crisp 8×8 arrow sprite near the HUD/player continuously points toward the next waypoint (`wp_x[next_wp], wp_y[next_wp]`).
- **Wrong-Way Alert:** If the player faces >110° away from the next waypoint for 0.5 seconds, flash `WRONG WAY!` in the HUD.
- **Clean Respawn:** When wrecked, the car respawns centered on the track at the last passed waypoint, aligned straight toward the next waypoint, with a 1-second pulsing directional arrow so spinout deaths never disorient the player.

---

## 4. Track Surfaces, Hazards, Pickups & Pit Lane

### Pickups + Crash 'N Burn Pit Stops (Dual Tension)
- **Track Pickups (Micro-Objectives):** Off-line **Ammo Crates** refill Front + Rear ammo and grant a small boost chunk; **Boost Pads** reward risky lines. They keep the player's eyes constantly hunting small targets.
- **Pit Lane Bay (Strategic Risk/Reward):** Every track includes a clearly marked **Pit Lane** parallel to the finish straight. Driving through the Pit Lane caps speed to 50% while rapidly **repairing Armor** and **restocking full Ammo**.
  - *Strategic Tension:* Wrecking still respawns you after a 3-second penalty + repair fee (preventing cheap instant-loss frustration), so pitting at low Armor becomes a deliberate high-stakes choice: sacrifice 1st place for a full repair and reload, or stay out and gamble on surviving the final lap.

### Readable, Impactful Hazards
Every surface must deliver immediate visual, audio, and physical feedback so players never wonder what a hazard does:

| Surface | Visual Cue | Audio / Feel | Mechanical Effect |
| --- | --- | --- | --- |
| **Boost Pad (`=`)** | Animated chevron pulse | High-energy surge SFX + exhaust flash | Instant +50% speed burst for 1 second |
| **Electric Hazard (`!`)** | Flickering arc tiles | Sharp zap SFX + 4-frame screen shake | Deals 2 damage + 1-second EMP slow |
| **Sludge / Oil (`~`)** | Glossy dark slick | Wet skid SFX + car wobble | Heavy 45% drag; breaks boost |
| **Rough Grating (`:`)** | Industrial mesh | Low rumble SFX + minor steering jitter | Mild 20% speed drag |
| **Pit Lane (`P`)** | Gold checkered repair bay | Wrench/recharge chime ticks | Speed capped at 50%; repairs +3 Armor & +2 Ammo per 0.5s |

---

## 5. Loadout Architecture & Clear UI/UX

To eliminate confusion around what overrides what, every player car follows a strict, always-visible **Loadout Schema**:

- **1 Front Weapon** (replaces current Front Weapon when bought)
- **1 Rear / Tactical Gadget** (replaces current Rear Gadget when bought)
- **1 Chassis / Armor Tier** (Engine, Plating, Tires, Ammo Rack — 3 upgrade levels each)
- **3 Mod Slots (`[1] [2] [3]`)** (visually displayed as 3 explicit boxes on the Hub, Pause, and Garage screens)

### Mandatory UI/UX Clarity Rules
1. **Dedicated "Your Car" Status Strip:** The Hub and Garage always display `MODS: 2/3` alongside your Front Gun and Rear Gadget so you never get blindsided on a 4th mod.
2. **Side-by-Side Mod Replacement View:** When buying or receiving a 4th mod, the replacement prompt displays **both** the incoming mod's full description **and** the currently highlighted equipped mod's full description before you confirm.
3. **No Auto-Dismissing Warnings:** All Black Market Heat increases, Cursed Mod warnings, and quest notifications **wait for an explicit `A` press** (with a 15-frame input lockout so accidental double-taps cannot skip them).
4. **Clear Slot-Override Tags in Shops:** Shop items display concise slot badges (`[FRONT]`, `[REAR]`, `[MOD 2/3]`, `[CURSE]`) so the player always knows whether an item adds to an empty slot or replaces equipped gear.

---

## 6. Playable Driver Classes (Roguelike Archetypes)

Each driver is a distinct class with a starting Front Gun, Rear Gadget, stat profile, and gameplay-warping passive. Two are unlocked at launch; two require **completing real in-game objectives**.

| Driver Slot | Archetype | Front / Rear Loadout | Class Passive | Unlock Condition |
| --- | --- | --- | --- | --- |
| **[Starter 1 — Hustler]** | Balanced Brawler | Blaster / Oil Slick | **Dirty Money:** +20% Cred from wrecks and bets | Unlocked at start |
| **[Starter 2 — Assassin]** | Drift Speedster | Twin Pulse / Smoke-Oil | **Apex Charge:** Natural drifts charge Boost 2× faster; drift-boost grants brief evasion | Unlocked at start |
| **[Unlock 1 — Enforcer]** | Heavy Bruiser | Heavy Cannon / Mines | **Battering Ram:** Ramming while boosting deals heavy damage and steals +2 Armor | Win 1 full run |
| **[Unlock 2 — Netrunner / Hex]** | Technical Sniper | Rail Piercer / EMP Pulse | **Overcharge:** Crates give +2 bonus ammo; EMP blasts briefly disable rival weapons | **Complete** the Arcology Extraction Quest race (not just accept it) |

*(Note: Assign final protagonist names to the bracketed slots once you finalize who is playable vs. who stays an NPC rival.)*

---

## 7. Weapons, Gadgets, Mods & Black Market Risk

### Weapons & Gadgets
- **Front Weapons (`B`):**
  - **Blaster:** Fast, reliable forward shots (low cooldown, 2 dmg).
  - **Twin Pulse:** Wide dual-bolt spread for close-range brawling (2×2 dmg).
  - **Homing Missile:** Tracks nearest rival ahead (medium cooldown, 4 dmg).
  - **Rail Piercer** *(Black Market / Unlock)*: High-velocity beam piercing multiple cars (5 dmg).
- **Rear / Tactical Gadgets (`D-pad Down`):**
  - **Mines:** Dropped behind you; heavy blast (5 dmg + spinout).
  - **Oil Slick:** Wide hazard behind you; causes rival spinout + speed drop.
  - **EMP Pulse:** 360° shockwave around your car; kills rival boost, slows them 2s, deals 2 dmg.
  - **Smoke / Chaff:** Breaks incoming missile locks and briefly blinds trailing AI aim.

### Roguelike Mods (3 Slots)
- **Garage Common Mods (Synergy-Driven):**
  - *Scrap Magnet* (Wrecks repair 4 Armor) · *Overclock* (Landing hits refills Boost) · *Ricochet* (Front shots bounce off walls) · *Ghost Plating* (Ignore first hit each lap) · *Drift Shock* (Completing a drift-boost fires a mini EMP) · *Nitro Tank* (+50% Boost capacity) · *Ammo Magnet* (Crates give double ammo) · *Spike Ram* (Ramming deals damage) · *Leech Rounds* (Hits repair 1 Armor) · *Slipstream* (Tailgating charges Boost) · *Auto-Repair* (+3 Armor per lap) · *Bounty Chip* (+50% Wreck Cred).
- **Black Market Cursed Mods (High Risk / High Reward):**
  - *Glass Cannon:* 2× weapon damage / Curse: take 2× damage.
  - *Overdrive Core:* Massive top speed / Curse: wider drift arc & slower deceleration.
  - *Blood Money:* 2× race Cred / Curse: +1 Heat after every race.
  - *Phantom Chassis:* Phase through cars & immune to missile locks / Curse: -4 max Armor.

### Heat System (0–5) & Busted Event
- Black Market deals and illegal side-hustles raise **Heat (0 to 5)**.
- Each race has a **Heat × 18%** chance that an armored **Enforcer** enters the track to hunt you specifically (wrecking it pays a big bounty and drops Heat by 1).
- At **Heat 5**, you trigger **BUSTED** before the next race: **Pay Fine (150 Cred)**, **Surrender a Mod** (choose which one!), **Run the Gauntlet** (armored hunter next race; Top 2 wipes Heat to 0 + 100 Cred), or **Call an Allied Rival** (if any Rival is at `+2` or higher, they clear Heat to 1 at the cost of `-1` Affinity).

---

## 8. The Rivalry System & Transparent Story Choices

### Core Rival Cast
- **Sable Kane ("Nightfall"):** Cool, flirtatious, calculating street racer (icy platinum hair, geometric aged-gold glasses, midnight-navy bomber, black cropped tank, draped gold chain belt). Connected to the city's high-stakes underground syndicate.
- **Vance Rook ("Crossfire"):** Cocky, reckless adrenaline junkie (swept-back dark steel-blue hair, faint cheek scar, midnight-navy leather moto-trench, fingerless driving gloves). Obsessed with speed, wrecks, and ego.
- **[Rival #3 — Corporate/Apex Ace]:** Placeholder for your third core rival (e.g., sleek corporate-backed champion or rival enforcer).
- **[Final Boss — Zero Point Champion]:** The reigning legend waiting at Race 7.

### Rival Affinity (`-3` NEMESIS to `+3` RIDE OR DIE)
Every core rival has a clear visual meter (**3 Red Pips = Nemesis**, **0 = Neutral**, **3 Gold Pips = Ride or Die**):
- **On-Track Impact:**
  - **Wreck a rival during a race:** `-1` Affinity + instant Bounty Cred + HUD taunt.
  - **Beat them clean (finish ahead without wrecking them):** `+1` Affinity (earned respect, once per race).
- **Gameplay Payoff:**
  - **ALLY (`+2` / `+3`):** Won't lock homing missiles on you unless you're in 1st; targets your Nemesis instead; unlocks unique between-race perks (**Sable:** -25% Black Market prices & scrubs 1 Heat; **Vance:** Free Nitro boost & +25% Wreck Bounties; **[Rival #3]:** -20% Garage prices & Bust bailout).
  - **NEMESIS (`-2` / `-3`):** Enters races **Enraged** (faster, hunts you specifically, pre-race trash-talk portrait) and pays **DOUBLE Bounty Cred** when wrecked—making an aggressive "make enemies, farm bounties" playstyle genuinely viable.

### Transparent Story Events & Active Unlock Quests
- **No Blind Guessing:** Every story event displays concise, color-coded **Outcome Preview Tags** directly under each choice so the player understands the exact gamble:
  - *Example:* `1. INSTALL PROTOTYPE  [+1 CURSED MOD, +1 HEAT]`
  - *Example:* `2. RUN EXTRACTION     [QUEST: TOP 2 VS ENFORCER -> UNLOCK HEX]`
  - *Example:* `3. WALK AWAY          [SAFE, NO CHANGE]`
- **Real Quest Completion:** Special unlocks (like rescuing the 4th driver) arm an **Active Race Objective** banner on the Race Intro screen and pause menu. Completing the objective in the race triggers the unlock celebration on the Results screen; failing it leaves the driver locked for a future run.

---

## 9. Run Progression, Branching Contracts & Endings

A run spans **7 Races** (3 Megacity Districts × 2 Races + **Zero Point Finale**).

### Branching Contract Forks (Districts 2 & 3)
At the start of Districts 2 and 3, the player picks **1 of 2 Contract Cards** instead of following a rigid linear list. Each contract specifies:
- **Track & Style:** (e.g., *Glass Skyway* — wide/fast vs. *Rain-Slicked Docks* — tight/technical)
- **Race Mutator:** (e.g., *Rainstorm* [slicker drifts], *Bounty Frenzy* [2× wreck Cred], *Enforcer Patrol* [guaranteed hunter], *Heavy Traffic* [extra ammo crates])
- **Featured Rival & Payout:** Lets the player steer their run toward their favorite build, Rival Affinity, or risk appetite.

### Strikes (Bailouts) & Dynamic Endings
- Finish **Top 3** to advance; 4th place (or retiring) costs **1 Bailout/Strike** (3 Strikes ends the run).
- Beating the **Zero Point Finale (1st Place)** checks your Rival states and Heat to award one of **5 Distinct Endings** (tracked in the Records checklist):
  1. **Ride or Die — Nightfall:** Won with Sable Kane at `+2` or higher.
  2. **Ride or Die — Crossfire:** Won with Vance Rook at `+2` or higher.
  3. **Ride or Die — [Rival #3]:** Won with Rival #3 at `+2` or higher.
  4. **Crown of Ash (Solo Menace):** Won with no Allies (or 2+ Nemeses)—feared by the entire city.
  5. **Most Wanted:** Won at Heat 4–5 (or after surviving a Gauntlet) as an unstoppable outlaw.

---

## 10. Data-Driven Editing, Art Pipeline & Audio

### Zero-C Editing Pipeline (`tools/export_data.py`)
To let you tune balance, tweak controls, and rewrite story/dialogue without touching C or spending AI credits, add a small Python build step (just like `tools/make_tracks.py`) that compiles:
- `data/balance.json` → Driver classes, rival stats, speeds, armor, weapon damage/cooldowns, mod effects, shop prices.
- `data/story.json` → Rival dialogue, choice text, preview tags, quest triggers, and endings.

### Aseprite Art Pipeline (`res/` + `src/gfx.c`)
Replace any PNG in `res/` (Indexed color, **exact 4-color palette**; index 0 = background/transparent, 1 = dark outline, 2 = midtone, 3 = highlight) and run `make`:
- `res/portraits/*.png` — **48×48 px** (6×6 tiles, 1 palette per character)
- `res/sprites.png` — **128×48 px** (16×16 cells; 5 car angles N→E auto-flipped to 16 directions)
- `res/tracktiles.png` — **128×32 px** (16×16 metatiles)
- `res/title.png` — **160×48 px** (max 136 unique 8×8 tiles)
- **Audio Upgrade Path:** Swap the temporary note-table synth in `src/music.c` for **hUGEDriver** + hUGETracker tracks once core gameplay is locked.

---

## 11. Verified v1 Bug & Polish Checklist (For Next Code Pass)

1. **Lap Progress Soft-Lock (`src/race.c:261-275`, `src/race.h:14`):** `WP_RADIUS` (44 px) is narrower than wide corners on Races 3–5, so missing one waypoint permanently freezes `passed` and locks the player in 4th place. *Fix:* Widen `WP_RADIUS` to span full road width AND allow catch-up progression if the player crosses `next_wp + 1` or `next_wp + 2`.
2. **Title Screen Disabled `CONTINUE` Highlight Bug (`src/screens.c:71, 95`):** Moving the cursor across a grayed-out `CONTINUE` resets its row palette to bright white (`PAL_UI`). *Fix:* Preserve gray palette `6` on disabled rows when cursor leaves.
3. **Black Market Red Text Flashes Too Fast (`src/shop.c:291`):** `wait_frames(50)` auto-clears messages in <1 second. *Fix:* Wait for `A` press with a 15-frame input lockout.
4. **Hex Unlocks Immediately on Dialogue Accept (`src/story.c:241-246`):** *Fix:* Arm an active race quest flag and award the unlock on Results only when the race objective is completed.
5. **Duplicated Driver Data (`src/race.c:31-37`, `src/screens.c:29-31, 134`, `src/main.c:49`):** *Fix:* Consolidate all driver stats and loadouts into a single data table generated from `data/balance.json`.
6. **Respawn Disorientation & Blind Corners (`src/race.c:219-232, 481`):** *Fix:* Add velocity-based camera look-ahead (16–24 px), a next-waypoint arrow sprite, `"WRONG WAY!"` alert, and clean track-aligned respawns.
7. **Low Speed, Weak Rubber-Banding & Low Action (`src/race.c`, `src/rivals.c`, `src/weapons.c`):** *Fix:* Raise top speeds, double armor pools, increase AI aggression and pack rubber-banding, add screen shake + hitstop, and convert drifting to natural high-speed drift-boost.
