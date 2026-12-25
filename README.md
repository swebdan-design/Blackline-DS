# Blackline

A skateboarding game for the Nintendo DS. Third person, one open district, simulator tricks, drawn in two inks.

![Skating the street](docs/street.png) ![Running on foot](docs/run.png) ![Grinding a ledge](docs/grind.png) ![Loud](docs/loud.png) ![Cheats](docs/cheats.png)

## Controls

| | On the board | On foot |
|---|---|---|
| Up | push to full speed (he keeps himself rolling) | walk |
| Down | brake, and stay stopped | walk |
| Left / Right | steer; spin in the air; balance a grind | walk |
| B | hold to crouch, let go to ollie. With L held: nollie | jump, or climb a steep bank |
| Y, in the air or with B held | flip | |
| A, held in the air | grab | run |
| X, near an edge | grind | |
| L / R | spin faster in the air; slide on the ground; just after coming down a wall: revert | turn the camera |
| L + R | get off the board | |
| Y, standing still | get off the board | get back on |
| Up then Down / Down then Up | manual / nose manual, then Up and Down to balance | |
| Select | tap: back to the marker. Hold: set the marker | same |
| Start | menu | menu |

| With | Y | A | X |
|---|---|---|---|
| nothing | Kickflip | Indy | 50-50, or a boardslide if you are across it |
| Left | Kickflip | Melon | |
| Right | Heelflip | Stalefish | |
| Down | Shove-it | Tailgrab | 5-0 |
| Up | 360 shove | Nosegrab | Nosegrind |
| Down + Left / Right | Varial flip / Varial heel | | |
| Up + Left / Right | 360 flip / Laser flip | | |

The board rolls the way you press. Riding the other way round, after a 180, left is the heelflip and right the kickflip. Press Y again before the board comes round for a double. Hold L or R at the lip of a curved wall to hop out on to the street, and X to grind the coping.

## In the district

- **The Cut**, a drained canal with curved walls. Three valves drain the rest of it: walk up to one and tap L and R in turn.
- **The Pipe**, **the Square** (a guard turns up if you stay) and **the Tanks**, a set of bowls.
- **Lines.** Two or more tricks in a row is a line. Your best four stay drawn on the ground.
- **The pill.** Take it and the city goes Loud: full colour, wall rides, tags, and your saved lines lifted into the air as rails.
- **Rides** (Start, Ride): board, shopping trolley, office chair, bathtub (it floats), sofa.
- **Move it** (Start, Move it): put down up to four planks, barriers and cones.
- **Cheats** (Start, Options, Cheats): Spider (hold R to swing), Moon, Never fall, Rocket, Ice, Giant, Paper, Big head, and one that unlocks with the pill.

## Build

With Docker:

    docker run --rm -v "$PWD":/work -w /work skylyrac/blocksds:slim-latest make

or with [BlocksDS](https://blocksds.skylyrac.net) installed, `make`. Either gives `blackline.nds`. Copy it to a flashcard or open it in an emulator. Progress is kept in `/blackline.sav` on the card.

## How it is made

- `arm9/sim.c` the skating, 60 steps a second. `arm9/world.c` the district: the same calls make the solid shape and the picture.
- `arm9/render.c` the 3D chip draws greys and outlines. As each picture is shown, the video hardware mixes the next one with a dot pattern, which leaves two inks, so it runs at 60 pictures a second in an emulator. Loud skips that step.
- `arm9/skater.c` everything that moves. `arm9/ui.c` the lower screen, drawn in whatever time the top one leaves. `arm9/audio.c` and `arm7/main.c` sound.
- `tools/sound.py` makes every sound from scratch. There is a draft of a band in `audio.c`; it is switched off for now.

## Tests

    gcc -O2 -fsanitize=address,undefined -o /tmp/sim tests/sim_check.c arm9/sim.c arm9/world.c arm9/mesh.c arm9/models.c -lm && /tmp/sim
    make clean && make DEFINES=-DPROBE && python3 tests/play.py 1 50

    gcc -O2 -o /tmp/fuzz tests/fuzz.c arm9/sim.c arm9/world.c arm9/mesh.c arm9/models.c -lm && /tmp/fuzz

The last one tries every ledge, bridge and corner, and reports anywhere he gets stuck or the camera ends up inside something. The first plays scripted and random skating without a DS. The second presses random buttons in melonDS (the libretro core; set `MELONDS_CORE`). `tests/save.py` checks saving with a virtual card.

## Models

The board and the skater on it are made in Blender by a script, which writes `arm9/models.c` and `arm9/models.h`:

    pip install bpy
    python3 tools/models.py preview.png

## Art from Nightjar

The runner, the web swing, the people, the cars, the shop fronts, the walls and the signs come from Nightjar. A script reads a copy of that project, changes nothing in it, and writes `data/nj.bin` and `arm9/nj.h`:

    node tools/nightjar.js ../nightjar
