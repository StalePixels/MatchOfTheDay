# Tests

The original must be in `original/`. The tests on the computer need a Python with SkoolKit, and `cc`.

- `rules/rules.py [-v] [-w WEEKS] SEED ...` plays careers twice: with the original's own code on a simulated Spectrum, and with `src/rules` compiled for this computer. Both get the same random seed and the same decisions. After each slot, match, transfer and season, every byte of the state must be the same. An even seed keeps its job, a multiple of 4 goes up each season, an odd one is sacked at times. 86 weeks are two seasons.
- `rules/z80.py [-b release|debug] [-w WEEKS] SEED ...` runs the rules from the finished NEX in a Z80 emulator, and compares them with those of this computer. It shows faults of the compiler. `TICKS` names the program `z88dk-ticks`. Run it for each type of build: their code is not the same.
- `rules/scenes.py` plays the 20 scenes of the highlights in both directions, the original's code against `src/screens/highlights.c`. After each pass every man must be at the same place.
- `../tools/map/check.py` decodes every item of `tools/map/map.json`.
- `../tools/masks.py check` and `../tools/scenes.py check` compare the finished pictures with their masks.
- `clean.py FILE ...` looks for parts of the original in the NEX and in other files.

On the Next, in the emulator:

| Variable | |
|---|---|
| `PINESY_HARNESS` | the folder of pinesy-harness |
| `PINESY_HARNESS_IMAGES` | a folder for copies of the SD card |
| `MATCH_BUILD` | `release`, the default, or `debug` |

`next/next.py PLAN ...` starts the NEX from NextZXOS and runs `next/PLAN.plan.lua`. The pictures and logs are in `build/test/PLAN/`. `next/next.lua` has what a plan can call.

| Plan | |
|---|---|
| `look`, `look2` | a picture of each screen |
| `season`, `season2`, `season3` | parts of a season with all matches: the start, the cup, the end and the next season. After them, `next/season.py` takes the same steps with the rules on the computer and compares the state after each |
| `match` | plays the highlights to the results, with pictures |
| `time`, `time60` | a new picture on each frame, and 50 steps a second, at 50 and 60 Hz |
| `shots` | the scenes for the screenshots in `docs/screenshots` |
| `save` | save, load, and a file that is damaged |
| `play` | what a player does by hand: the diary, the team, sessions, a purchase, a sale, the four controls |
| `download` | the original comes from the server. It uses the network, and takes minutes |
| `missing` | without the original, the start-up says so |
