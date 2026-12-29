# Match Of The Day

Match Of The Day is the football management game that Zeppelin Premier published in 1992, written and drawn by John Carlyle. This is an enhanced version for the ZX Spectrum Next. It plays the same game from your own copy of the original, with 256-colour pictures, sprites and much shorter waits. It is made with [SPO/OGE](https://github.com/StalePixels/SPOOGE).

You are the new manager of a club in Division 4. You choose the team, look after the players with your physio and trainer, send out the scout, buy and sell, and watch the highlights of your match on television.

<img src="docs/screenshots/office.png" width="256" height="192" alt="The physio behind his desk in the office"> <img src="docs/screenshots/desk.png" width="256" height="192" alt="The diary of a day, and the twelve icons of the desk"> <img src="docs/screenshots/highlights.png" width="256" height="192" alt="The highlights: an attack on half a pitch, with the score">

## Get the game

The game is on SPUN, the Next's package manager: [Match Of The Day Enhancer](https://spun.nextbestnetwork.com/catalogue/oyw7za). On a Next with SPUN:

```
.spun get oyw7za
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/oyw7za/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/match_of_the_day](https://www.stalepixels.com/dev/spooge/match_of_the_day/).

## What you need

- A ZX Spectrum Next.
- `MatchOfTheDay.nex`.
- The original, `Match Of The Day Tape Master Disk - Side A.dsk`, 194816 bytes. The program downloads it at the first start when the Next is on a WiFi network. Or put it in the folder of the NEX yourself.

Nothing of the original is in the NEX. Without the disk image the program stops at its first screen and says what is missing.

## Controls

Press 1 to 4 at the start.

| | Left, right, up, down | Fire |
|---|---|---|
| 1 Keyboard | O, P, Q, A | M |
| 2 Sinclair | 6, 7, 9, 8 | 0 |
| 3 Kempston | joystick | fire |
| 4 Cursor | 5, 8, 7, 6 | 0 |

## The desk

The left page is your diary: one day with five slots. The icons at the right are what you can do.

- Press fire on one of the first six icons to pick it up, and fire again on a slot to put it there. They are the team selection, the physio, transfers, the trainer, the scout, and the matches of the week.
- Press fire on an icon in the diary to take it out.
- Press fire on `>` at the top of the bar to do what the slot now says, and to go on to the next one.
- `»` and `«` turn to the next day and back. You can plan six days.
- The other icons work at once: the money, the table, the fixtures, save and load, highlights on and off, and the makers.

There is a league match every Saturday, and cup matches on Wednesdays later in the season.

In the team selection, fire on a name does what the pointer says: a position, `FT` to offer him for a free transfer, or `INFO` to look at him. Fire next to the names changes the pointer.

Save writes `MatchOfTheDay.sav` in the folder of the program. There is one saved game.

## Build

You need Docker, git, GNU make and Python 3.9 or later.

```
git submodule update --init
make release        build/release/MatchOfTheDay.nex
make                build/debug/MatchOfTheDay.nex, for work on the program
```

The build does not need the original. `AGENTS.md` describes the program, `docs/map.md` the original, and `test/README.md` the tests.

The program is in C for z88dk, on the framework [Git Init to Games Hit](https://github.com/StalePixels/gitinit2gameshit).

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
