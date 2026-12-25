# Blackline

A skateboarding game for the Nintendo DS. Third person, one open district, simulator tricks, drawn in two inks.

![Skating the street](docs/street.png) ![Loud](docs/loud.png) ![Cheats](docs/cheats.png)

## Controls

| | On the board | On foot |
|---|---|---|
| A | push (hold) | run |
| B | hold to load, then a direction pops | jump, or climb a steep bank |
| Up / Left / Right / Y while B is held | ollie / kickflip / heelflip / shove-it | |
| D-pad | steer; flip again in the air | walk |
| B or Down in the air | catch the flip | |
| X | nollie | |
| L / R | lean, spin, balance a grind | turn the camera |
| L + R | brake; grab in the air | |
| Up / Down, held | nose manual / manual; choose the grind | |
| Y, going slowly | step off | get back on |
| Select | tap: back to the marker. Hold: set the marker | same |
| Start | menu | menu |

Hold Up at the lip of a curved wall to hop out on to the street. Hold Up or Down to grind coping.

## In the district

- **The Cut**, a drained canal with curved walls. Three valves drain the rest of it: walk up to one and tap L and R in turn.
- **The Pipe**, **the Square** (a guard turns up if you stay) and **the Tanks**, a set of bowls.
- **Lines.** Two or more tricks in a row is a line. Your best four stay drawn on the ground.
- **The pill.** Take it and the city goes Loud: full colour, up to 60 pictures a second, wall rides, tags, and your saved lines lifted into the air as rails.
- **Rides** (Start, Ride): board, shopping trolley, office chair, bathtub (it floats), sofa.
- **Move it** (Start, Move it): put down up to four planks, barriers and cones.
- **Cheats** (Start, Options, Cheats): Spider (hold R to swing), Moon, Never fall, Rocket, Ice, Giant, Paper, Big head, and one that unlocks with the pill.

## Build

With Docker:

    docker run --rm -v "$PWD":/work -w /work skylyrac/blocksds:slim-latest make

or with [BlocksDS](https://blocksds.skylyrac.net) installed, `make`. Either gives `blackline.nds`. Copy it to a flashcard or open it in an emulator. Progress is kept in `/blackline.sav` on the card.

## How it is made

- `arm9/sim.c` the skating, 60 steps a second. `arm9/world.c` the district: the same calls make the solid shape and the picture.
- `arm9/render.c` the 3D chip draws greys and outlines; the finished picture is captured and turned into two inks. Loud skips that step.
- `arm9/skater.c` everything that moves. `arm9/ui.c` the lower screen. `arm9/audio.c` and `arm7/main.c` sound.
- `tools/sound.py` makes every sound from scratch. There is a draft of a band in `audio.c`; it is switched off for now.

## Tests

    gcc -O2 -fsanitize=address,undefined -o /tmp/sim tests/sim_check.c arm9/sim.c arm9/world.c arm9/mesh.c -lm && /tmp/sim
    make clean && make DEFINES=-DPROBE && python3 tests/play.py 1 50

The first plays scripted and random skating without a DS. The second presses random buttons in melonDS (the libretro core; set `MELONDS_CORE`). `tests/save.py` checks saving with a virtual card.
