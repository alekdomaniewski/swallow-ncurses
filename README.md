# Swallow

A terminal arcade game written in C-style C++ with ncurses, in a single source file. You fly a bird, catch falling stars, avoid hunters, and can call a taxi for safety.

I made this project in my first year of university, at Gdańsk University of Technology (first semester, winter 2025/26). I cleaned it up in December 2026.

![Gameplay: the bird, falling stars, hunters and the taxi](docs/gameplay.gif)

| Level select | Leaderboard |
|---|---|
| ![Level select menu](docs/level-select.png) | ![Leaderboard screen](docs/leaderboard.png) |

![Level 4 with the stats box below the map](docs/gameplay.png)

## Features

- Five levels, each described by one line of `config.txt`. You pick the starting level.
- Hunters in six shapes that bounce off the walls, stop to aim and then dash at you.
- Difficulty grows during a level: hunters get faster, bounce more and appear in larger numbers.
- A taxi that protects the bird while it is inside.
- Five speed levels for the bird.
- Stars blink faster as they get close to the bottom.
- Scores are saved to `playerlog.txt`. The top 10 are shown at startup once that file exists.

## Controls

| Key | Action |
|---|---|
| `w` `a` `s` `d` | Fly up, left, down, right. The bird keeps moving in that direction. |
| `o` / `p` | Slower / faster (speed 1 to 5) |
| `t` | Call the taxi |
| `e` | Get into or out of the taxi (get close to it first) |
| `q` | Quit |

In the level menu, use `w` and `s` to move and Enter to select.

## Rules

Collect the required number of stars before the time runs out. You start with 100 HP, and HP carries over to the next level. The game ends when HP or time runs out. Finishing level 5 wins the game.

| Level | Stars | Time (s) | HP lost per hit |
|---|---|---|---|
| 1 | 10 | 60 | 5 |
| 2 | 15 | 60 | 5 |
| 3 | 20 | 90 | 10 |
| 4 | 25 | 120 | 10 |
| 5 | 30 | 160 | 15 |

Scoring:

| Event | Points |
|---|---|
| Star collected | +100 |
| Hit by a hunter | -200 |
| Level finished | +1000 |
| Every second of play | -2 |

The score is saved when you win, die or run out of time. It is not saved if you quit with `q` during play.

**Hunters** are drawn with an `H`. The digit on a hunter is the number of wall bounces it has left.

**The taxi** (`[888]`) enters from the side nearer to the bird and crosses the screen. Hunters cannot hit you while you are inside. It leaves when it reaches the other side, and you can call it again 300 frames (about 5 seconds) later.

## Build and run

Debian or Ubuntu:

```sh
sudo apt install g++ make libncurses-dev
```

macOS:

```sh
xcode-select --install
```

Then, in the project folder:

```sh
make
make run
```

The terminal must be at least **54 rows x 150 columns** with the shipped config. The game reads `config.txt` from the current folder.

## How it works

Everything is in `main.cpp`.

- **Levels:** `load_levels` counts the lines of `config.txt`, `malloc`s an array of `LevelConfig` and fills it with `fscanf`. `is_level_valid` rejects values that would crash the game or make it unplayable.
- **Game loop:** `game_loop` reads a key without blocking, updates the objects, draws them and sleeps for 16 ms (`FRAME_MS`), which gives about 60 frames per second.
- **Hunter state machine:** `hunter_ai` switches each hunter between flying, aiming and dashing. A hunter that is nearly level with the bird, horizontally or vertically, stops for 20 frames. It then dashes at twice the level's maximum hunter speed until it hits a wall.
- **Collision map:** `alloc_map` allocates a 2D array row by row. Each frame `refresh_occupancy_map` marks the cells covered by the bird, and `hunter_collisions_physics` checks each hunter's cells against it.
- **Escalation:** at two points in each level, set in the config, `update_hunters` raises the speed of new hunters, `spawn_logic_hunters` gives them more bounces and `act_h_lim` raises the hunter limit.

## Level config

Levels can be edited without recompiling. [CONFIG.md](CONFIG.md) describes all 22 columns.

## Memory checks

AddressSanitizer found a heap use-after-free on exit: the level array was freed before the map height stored in it was used to free the collision map. It is fixed. `make debug` builds the game with AddressSanitizer and UndefinedBehaviorSanitizer. Start it with `./swallow`, and run `make clean && make` to return to the normal build.

## Known limitations

- Keys work only in lowercase, so Caps Lock disables the controls.
- Resizing the terminal during play can leave the picture garbled until the next level.
- Hunters on level 5 are drawn black on black, so they are nearly invisible.
- The macOS build has not been tested since the cleanup.
