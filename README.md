# Nigel Mansell's Grand Prix, enhanced for the ZX Spectrum Next

A new engine for the Formula 1 game of 1988, with the graphics in 256 colours, hardware sprites and up to 50 or 60 new pictures a second. The race, the rules and the circuits are the original's: sixteen Grands Prix, eight rivals, fuel, tyres, a turbo that you set by hand, and a radio that tells you what the pits think.

The program plays from the original +3 disk. Nothing of the original is in it. When the file is not on your SD card, the program downloads it. It is made with [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/monaco.png" width="256" height="192" alt="Eight cars go through a bend in Monaco, with palms behind them and the dashboard below"> <img src="docs/screenshots/title.png" width="256" height="192" alt="The title screen, with a yellow and blue car in front of a sunset"> <img src="docs/screenshots/detroit.png" width="256" height="192" alt="A bend to the left in Detroit, at 161 miles per hour">

## Get the game

The game is on SPUN, the Next's package manager: [Nigel Mansell's GP Enhancer](https://spun.nextbestnetwork.com/catalogue/42u7m4). On a Next with SPUN:

```
.spun get 42u7m4
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/42u7m4/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/nigel_mansells_grand_prix](https://www.stalepixels.com/dev/spooge/nigel_mansells_grand_prix/).

## Start

1. Put `NigelMansellsGrandPrix.nex` in a folder on the SD card.
2. Open it in the NextZXOS Browser. With no `Nigel Mansell's Grand Prix.dsk` beside it, it gets that file over WiFi.

## Keys

| Key | What it does |
|---|---|
| O, P | steer |
| A | gas |
| Z | brake |
| SPACE, or a key beside it | gear up with the gas, down without |
| 1 2 3 4 | turbo boost |
| H | hold. Any key of the game goes on |
| CAPS SHIFT and SPACE | leave |

A Kempston joystick, or a joystick that is the keys 6 to 0, works too: up is the gas, down is the brake, fire is the gear.

## The race

- Choose a practice on any circuit, or a championship of 5, 10 or 20 laps, or the full length.
- To start a race, qualify: one lap to warm up, then three laps for a time. The page of the circuit says how fast you must be.
- At the start, the lamps are red for 30 seconds. Do not move before the green ones. The third false start is the end.
- More boost is more power. It takes more fuel, wears the tyres and heats the engine. Lamps on the dashboard warn you.
- Steer right at the sign PITS to change the tyres. Stop in the pit lane, and the crew does the rest.
- An empty tank can have one more litre. Shake the wheel.
- The first six cars get 9, 6, 4, 3, 2 and 1 points. After the first race you can save the championship. It goes in `nmgp.sav`, in the folder of the program.

## Build

You need git, make, Python 3.9 or later and Docker.

```
git submodule update --init
make release
```

`build/release/NigelMansellsGrandPrix.nex` is the program. `AGENTS.md` says how it works, and `docs/map.md` describes the original.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
