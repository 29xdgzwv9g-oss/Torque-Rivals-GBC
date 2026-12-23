# Design review

An overall check of Torque Rivals against Jesse Schell's *The Art of Game
Design: A Book of Lenses*. Lens names are his; the opinions are about this game.

**The player we're designing for:** a guy who wants a quick hit of action, wants
to feel himself getting better, and would like the girl to notice.
**The one-line promise:** *drive fast, blow things up, get the girl.* Anything
that doesn't serve that line was cut.

## What each lens showed

| Lens | What was wrong | What it is now |
| --- | --- | --- |
| **Essential Experience** | You could finish a race without meeting anyone. The game is about combat, so an empty road is a failed race | Leave the pack behind and one of them lands on your tail in seconds |
| **Meaningful Choices** | Three race cards that looked different and played alike | No map. One shop per race, and not enough Cred for all of it: a mod now, a tune-up, or save for the rare one? |
| **Competition** | You could finish the game once and be done. Records were a list of your own laps | Leaderboards with initials for time, dares, damage, Cred and laps. The base game stays easy to finish; the boards are the hard mode |
| **Triangularity** | The safe way through a race was the only way | Dares: a sure race, or a harder one with Cred or a rare part on the line |
| **Skill** | The slide boost was the best thing in the game, and it stopped at one | Slides chain to X4. Speed raises Lucky Strike odds, so good driving becomes good shooting |
| **Fairness** | The Enforcer turned around and sat on you. Slicks piled up behind the leader | He chases from behind, warns, bursts, rests, leaves. One trap per rival, and you have two answers to it: turbo or a bullet |
| **Chance** | Shots only ever hit or missed | Lucky Strike: a surprise that is always *good* for the player, with a limit on bad luck |
| **Feedback** | Heat, Strikes and Bonds were three numbers with unclear effects | Flames bring the Enforcer. Hearts change the ending. Cred buys parts. Strikes end the season. One symbol, one meaning each |
| **Simplicity / Complexity** | Map nodes, elites, markets, busts, curses, chassis | All gone. Race, story, shop, race |
| **Challenge** | Rivals quietly matched your car's speed, so upgrades felt like nothing | Rivals level up on their own fixed schedule. What you buy is a real lead over it |
| **Story Machine** | Events were odd one-liners with a stat change | One story with a beginning, a turn (Zero takes her) and a choice. Four endings |
| **Character** | Two leads split the story, so neither had one | You are Vance. Sable is the rival, the reason and, if you earned it, the ally |
| **Endogenous Value** | Cred bought almost nothing, so it only piled up | Everything costs Cred: parts, tune-ups, and being good to Sable. Zero can buy you with it |
| **The Hero's Journey** | None | New guy, rivals, loss, showdown. Zero is Bowser. That's fine |

One caution from the **Character** lens: "rescue the girl" is a cliché because it
works, but it falls flat if she is only a trophy. So Sable is faster than you at
the start, and she breaks herself out. You don't carry her home. She picks you.

## How the difficulty behaves

The game can drive itself, which gives a rough measure. In 28 simulated first
seasons with random shopping and random dares:

- thirteen were won and fifteen ended at three strikes, after 10-15 race starts each;
- six of the losing seasons ended at Zero and nine in races 8 and 9;
- a season took 13 to 21 minutes of racing and menus.

New Game +, two seasons each at level 1 and level 3 from a car that was already
tuned: three of four won.

Before dares, seven of twelve seasons were won and all five losses were at Zero.
In those twelve, only two of the 74 starts in races 1 to 6 missed the goal, so
the first half had little at stake. That is what dares are for: they put
something on the line without making the early goals harder.

The autopilot takes dares at random, even ones its car is bad at. It loses about
two in three, and the lost Cred leaves it short of tune-ups for races 8 and 9.
Watch whether losing dares does the same to people. It never links
slides on purpose, so its results say little about how hard that dare is.

The autopilot drives cleanly but never plans. It says nothing about whether the
game is *fun*. Only people can tell you that.

## What is still weak

In the order I'd fix them.

1. **No person has played this version yet.** Hand it to five people who like racing
   games. Say nothing. Watch for three things: do they find the slide boost
   without being told, do they notice a Lucky Strike, do they want one more race?
2. **The art is placeholder.** Portraits are generated 48×48 shapes. Sable
   carries the story, so draw her first, with a second, smiling face for 5
   hearts. Then a kiss picture for Golden Hour; it is the reward for the game.
3. **Rivals look alike.** They differ in color, weapons and numbers. A distinct
   car outline each would do more than any new system.
4. **The Brute borrows the Enforcer's car body.** It needs its own drawing.
5. **Not tested on real hardware.** Everything here was checked in an emulator.
   Try it on a flash cart before ordering a cartridge, with the volume up.

## For the Unreal version

Worth carrying over: the slide chain, Lucky Strike on speed, the Enforcer's
chase-warn-burst-rest rhythm, and one shop per race. If you
want the *Crash 'N Burn* feel of drivers with faces and attitude, the heart
system gives you somewhere to put them. Leave the 20-character text and the ten-race season here: both exist
because of the cartridge.
