# Map of the original

Match Of The Day, Zeppelin Premier, 1992. The file is side A of the disk from which the publisher made the tapes. It is an EXTENDED disk image with a +3DOS file system: one reserved track, blocks of 1K, and a header of 128 bytes before the data of each file. `tools/map/map.json` has the place of every item. `tools/map/check.py` decodes all of them.

## The files on the disk

| File | Address | What it is |
|---|---|---|
| `MOTD` | BASIC | the loader of the finished tape |
| `MOTD.SCR` | 0x4000 | the loading screen, 6912 bytes |
| `MOTD.BIN` | 0x5FB4 to 0xFFFF | the game |
| `HIGH.BIN` | 0xC000, in bank 3 of a 128K | the match highlights |
| `LOADER.BIN`, `SAVER.BIN`, `DUMP` | | the programs that wrote the tape |

The loader puts 1 in 0x5FB3 on a 128K and 0 on a 48K, then jumps to 0x91DD. On a 48K there are no highlights. The new game is the 128K one.

The bytes in no item are the headers of the image, the directory, the +3DOS headers, the ends of blocks after a file, and empty sectors. In `MOTD.BIN` the parts called `unused/` are left over from other programs or are overwritten at the start.

Nothing is protected, scrambled or packed, except the two scenes. In those, a byte that is not 0 is itself, 0 and a count is a run of zeros, and 0 and 0 is the end. The result is 4096 bytes in the order of the screen, 256 x 128.

**There is no sound in either program.** They write to port 0xFE only for the border, and never to the AY.

## Pictures

| Item | Format |
|---|---|
| `scene/office`, `scene/studio` | packed; 512 colour bytes for each |
| `icon/*` | 14 icons of 32 x 32, each with 16 colour bytes after it |
| `pointer/*` | 8 pointers of 16 x 16; a row of AND mask, then a row of pixels |
| `face/hair`, `eyes`, `chin` | layers of a face, 40 wide, copied one over the other at rows 0, 17 and 24 |
| `face/nose` | 8 x 4, ORed at column 2, row 23 |
| `face/mouth` | 8 x 3 at column 2, row 30. Frame 1 is closed |
| `picture/toy`, `picture/screen` | moving parts of the office: the toy on the desk and the line on the computer |
| `pitch/tiles`, `pitch/map` | 25 tiles of 16 x 16, 16 x 11 of them for half a pitch. In the second half it is turned by 180 degrees |
| `player/way*`, `player/ball` | 16 x 10, 8 directions of 2 frames, and the ball. XORed on the pitch |
| `font/main` | 8 x 8 from character 0x20, printed at steps of 6 pixels, XORed |

A face is 5 bytes: hair, eyes, chin, nose, mouth. For a player they come from the low byte of his number: bits 0 and 1, bit 2, bits 3 and 4, bits 5 and 6, bit 7.

The window of the office shows the sun at one place in the first slot of a day, at another in the second, and not later. In weeks 16 to 19 the bushes have snow. The original does both with colour bytes.

In the office the eyes blink, the toy swings, and the computer has a cursor and a moving line. While somebody talks, the mouth moves in 20 steps of 8 frames.

## Texts

A text has a count first, then letters. 0, x, y is a place in pixels. 0xFF or the count ends it. The colours are set for whole areas after the text is printed, so everything on a screen appears at once.

`#` is a ball, `$` is a copyright sign, `@` is the pound, `<`, `=` and `>` are arrows of the desk, `[` and `\` are arrows up and down.

## Records

A player, 24 bytes at 0x5FB4 + 24 * (number - 1). There are 332.

| Offset | |
|---|---|
| 0 | initial and 7 letters |
| 8 | morale |
| 9, 10 | notoriety, popularity |
| 11 | fitness, 0 to 100 |
| 12 | position: 0 none, 1 GK, 2 DF, 3 MF, 4 AT, 5 SB |
| 13 to 16 | the best skill in GK, DF, MF, AT |
| 17 to 20 | the skill now |
| 21 | wage, 2 bytes |
| 23 | taken, while the clubs are filled |

A team, 17 bytes at 0x7ED4: 16 letters and the number of its club record, 1 to 20, or 0 when it is not in the player's division. 80 teams.

A club, 55 bytes at 0x8424.

| Offset | |
|---|---|
| 0 | 20 player numbers, 2 bytes each. 0 is none, and they are at the start |
| 40 to 45 | won, drawn, lost, goals for, goals against, points |
| 46 | money, 3 bytes |
| 49 | capacity, 2 bytes |
| 51 | last gate, 2 bytes |
| 53 | bad run: games lost in a row |
| 54 | bits 0 to 2: the line that it lacks, 1 GK to 4 AT. Bit 3: it sells. Bit 4: its players want to leave |

The four divisions are lists of 20 team numbers at 0x8870, in the order of the table.

## State, 0x88C0 to 0x8ABA

The tape save is 0x5FB4 to 0x8ABA.

| Address | |
|---|---|
| 88C0 | events: 6 days of 5 slots, today first. Bit 7: fixed |
| 88DE, 88DF | home and away team of the player's last match |
| 88E0 | its 12 scenes |
| 88EC | the player's team in that match |
| 88ED | the random number, 4 bytes |
| 88F1, 88F2 | 1 for a cup match; the cup round |
| 88F3 | the 12 scenes of the match being played |
| 88FF | the player on the panel |
| 8902 | the day on the desk, 1 to 6 from today |
| 8903, 8904 | its weekday, 1 to 6, and its week |
| 8905, 8906, 8907 | today, this week, the slot now, 1 to 5 |
| 8908, 8909 | the player's team, and its division, 1 to 4 |
| 890A | the league rounds played |
| 890B, 890C, 890D | physio, trainer, scout, 1 to 6 |
| 890E | the scout's job: 1 match, 2 free transfers, 3 signings |
| 890F | the text of the mark at the slot now |
| 8915 | highlights on |
| 8916 | days to the next point of fitness, for each of the 20 |
| 892A | training of each: bits 0 to 2 the days to the next point, bits 3 to 5 the skill, 1 to 4 |
| 893E | for sale, each |
| 8952 | since the last match, each: bit 0 injured, bit 1 lost form |
| 8966, 898E | free players and signings that the scout found: 20 of team and place in the club |
| 89B6, 89B7 | the position and the least skill that the scout looks for |
| 89B8, 89BE | the scout's report on both teams: team, morale, 4 lines |
| 89C4 | slots until the scout is back |
| 89CC | 1 when a club has asked for one of the player's men this week |
| 89CD, 89CF | that man, and the club |
| 89D0 | news: 1 sacked for money, 2 sacked for results, 3 a man has left |
| 89D1, 89D2 | an offer: 1 for a man, 2 of a job; the club of that job |
| 89D6 | results: home, goals, away, goals. 32 matches |
| 8A56 | teams left in the cup, 64 |
| 8A96 | changes each week, so that a cup round is every second week |
| 8A98 | the last cup winner |
| 8A9A, 8A9B | transfers of the week: up to 5 of player (2 bytes), from, to, sold |
| 8AB4 | the player's last gate |
| 8AB6 | the money of the season for each club of the division, 3 bytes |

## Arithmetic

Products are 16 bits and wrap. A division by 0 is a division by 1. Money is 24 bits.

The random number is 32 bits, high part H at 88EF and low part L at 88ED. The new low part is L + B, where the high byte of B is 2 * (high byte of L) + (bit 6 of H's high byte shifted out) and the low byte is the high byte of 4 * H. The new high part is H + D + carry, where D's low byte is the high byte of L turned left by one, and D's high byte is 2 * (low byte of H) + bit 7 of L. If the sum has bit 15 clear, 1 is added to L, and a carry goes on to H. Bit 15 of H is then cleared. The result is L. The interrupt takes 1 from H on every frame.

| Name | |
|---|---|
| r10 | low 4 bits, again until below 11: 0 to 10 |
| r100 | low 7 bits, again until below 101: 0 to 100 |
| r20 | r10 + r10, again when it is 0: 1 to 20 |
| r12 | 1 + r10 + (r10 and 1) |

## A new season

The player's division has 20 clubs. The record of a club is its place in the division list. Every club other than the player's gets 16 new men. At the first start all 20 do, and then the player chooses from them. A man is a random number from 1 to 332, and the next free one when he is taken.

- Positions of the 16: `table/positions`.
- Wage: base + multiplier * the sum of n r100, cut to tens (`table/wages`: base 2 bytes, n, multiplier).
- Skill: r100 and a mask, again until it is in the range (`table/skills`: from, below, mask). That total is shared: AT gets a random part, below what is left, then MF, then DF, and GK gets the rest. The skill now is the best less a random part of up to a third.
- Notoriety and popularity: r100 and 63, again until below the first and not below the second number of the table.
- Fitness: 90 + r10.
- Money of the season: m from `table/money`; (m / 2 + m * r10 / 10) * 100. Each club gets it before the first match.
- Money of a club at its start: 5 * wages + half of that money.
- Capacity: 18 * notoriety + 72 * popularity of the team. Above 60000 it is 60000 when the low byte is also above 0x5F.

The first match is on Saturday of week 1, slot 4. There is one on every Saturday, and a league round is at most 38. From week 19 to 29 there is a cup match in slot 5 of every second Wednesday. The season ends when week 39 comes.

At the end the last 3 of a division change places with the first 3 of the next. The player's men stay. His capacity grows by 10000 after a promotion and falls by 10000 after a relegation.

## Strength of a team

For each man with position 1 to 4: skill now * (fitness - 80) / 20 is added to the line of his position. His morale is 100 * best skill in that position / his best skill of all. A man with no position, or a substitute, has the morale 80 * sum of skills now / sum of best skills. A line is then multiplied by (sum of the morale of the men in the lines / 11) / 100. Notoriety and popularity are the sums for the men with a position. Wages count for all.

During a round, a man with no position or a substitute can lose form: from week 9 on, one random skill falls by 1.

## A club of the computer before a match

It has a physio and a trainer from `table/budgets`, by division: sessions, strength, cost. The men with a position get fitness first, then the others. The men with a popularity at or above `table/popularity_split` get training first, then the others. One man gets no more than the strength, what he lacks, and what is left. Training is for his position. A man with no position, or a substitute, gets it in a random one.

Then it chooses its team. Each man with a fitness above 80 has 4 values: skill now * (fitness - 80) / 20. In the order of `table/positions`, the man with the highest value in that position plays. When two are the same the later one plays. Then come two substitutes, with the highest DF and MF. The same choice is made for the player when he presses fire at the top left corner of the team selection.

## A match

1. The visitors bring 5 * notoriety + 18 * popularity, the home team 13 * notoriety + 54 * popularity. Each is divided by 20 and multiplied by 20 less the bad run. The gate is the sum, up to the capacity.
2. Both pay: gate * ticket (`table/ticket`) in, wages and `table/ground_cost` out. A club of the computer pays its staff from the table. The player pays his own staff.
3. There are 12 scenes. Two random ones are injuries, for a random side. 10 * MF of the visitors / (MF of both) are attacks of the visitors. The rest are attacks of the home team.
4. An attack: with 7 goals there are no more. AT * 100 / (AT + DF of the other side) must be above r100. Then up to 5 random men are tried, and the first with position AT shoots: his value * 100 / (his value + GK of the other side) must be above r100.
5. An injury: a random man with position 1 to 4 loses r20 + r20 fitness. The first substitute takes his place when he is fitter. With no substitute, the man leaves when his fitness is below 80.
6. The loser's lack is the line in which the winner was most above it.

Codes of the scenes: 1 to 20 a goal of the home team, 21 to 40 a goal of the visitors, 0x51 and 0x52 an attack that fails, 0x29 to 0x3C and 0x3D to 0x50 an injury, 0x63 nothing.

The table is sorted by points, then goal difference, then games won.

After the round, each club:

- With 9 games lost in a row: the player is sacked. Another club offers the player its job, and its bad run is 0.
- It sells when 20 * wages is at or above ticket * (7 * notoriety + 29 * popularity) * (20 - bad run). It also sells after 2 or more lost games with 20 men.
- A man with a fitness above 90 loses 1 to 4 points in one of four cases.
- At a club of the computer, a man wants to leave when half of his morale is below 100 * his notoriety / (notoriety of the team + 1). The players want to leave when there are 21 points: 1 for each such man, and 20 more when he has no position.

From week 29 on nobody buys or sells.

## Transfers before a round

For each other club with a lack, until one asks: the player's men from the last to the first. The limit is half of the club's line, or 1.5 times for GK. A man who is for sale and has no position leaves for nothing when his skill is above half of the limit in one of four cases, and above 1 to 3 in the others. Otherwise the club asks for the first man above the limit, when an eighth of its money is above 13 weeks of his wage.

Then the club looks at the other clubs, from record 20 down: first at those with men who want to leave, for a man with no position above half of the limit, with morale / 22 below 10 * notoriety / notoriety of his team. Then at those that sell, for a man above the limit at 10 weeks of wage, or 13 when he has a position.

## The cup

In week 19 the first 64 teams of the divisions are drawn. When the player is not one of them, he takes the place of the last. The pairs are neighbours in the list. Each side has r10 goals, again until below 7 less its division, and never the same as the other.

## The desk

The desk has the slots of one day at the left and 12 icons at the right. Icons 1 to 6 go to a slot: selection, physio, transfers, trainer, scout, matches. The others work at once: cash flow, table, fixtures, tape, highlights on and off, credits. A slot of today that is past takes no icon, and a fixed event does not go away. The mark at the top of the bar starts the slot, and the two others change the day.

An icon in the hand moves in steps of 8 pixels, one in 2 frames. The pointer moves 2 pixels a frame, and 4 after 16 frames.

The scout goes away for 5 slots. His visit is put in the first free slot from that one of the next day on.

A physio or trainer has a number of sessions and a number of days for one point (`staff/*`: 11 letters, face, wage, sessions, days). A new physio or trainer starts with nobody.

## Highlights

The studio, with 4 texts before, between and after the halves. Which text comes depends on the score and a random number. A mouth moves in 16 steps of 10 frames.

A half is 6 of the 12 scenes. A scene is one of 20: 1 to 10 are goals and 11 to 20 fail. It is turned by 180 degrees for the side that plays down. A scene has 9 scripts: the ball, 7 men and the keeper, with colours by the last byte of each record in `data/men`: 0 the ball, 1 the side that attacks, 2 the other, 3 the keeper. The player's team is yellow, the other magenta, the keeper white. A script is x, y, then runs of way, x, y, speed. 0xFE comes before each further run, 0xFC takes the man away, 0xFB ends the scene. With none of them the man stands. 0xFF at the start is no man. A pass takes 2 frames, and a man moves speed + 1 pixels in it on a straight line. His legs change every 5 passes, when they do.

After each scene the score is printed.

## Faults

- After an away match the player pays the staff of the table, not his own.
- In the highlights of a cup match at home the goals of both sides are changed over.
- When the player buys a man, the other club gets no money.
- When the player sells a man, that man is lost. The buyer gets the man that the market looked at last.
- The limit for a man who is for sale counts in one of four cases only.
- When one of the player's men leaves, the lists of his men move up, but the last entry stays. The first entry of the next list in memory is cleared: training after fitness, for sale after training.
- At half time, when one side leads, the first comment of the list always comes. The random number is not used.
- After 7 goals of one side, the scene is always an attack of the home team.

## Time

One frame is 70908 T-states. A fade is 24 frames. The new season and a round take seconds of calculation with "please wait"; the rules do not depend on it.
