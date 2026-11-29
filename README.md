# The Last Train

CS-1002 Programming Fundamentals, Semester Project.
A deterministic text-based rescue game in C++ (no classes, no structs).

**Team:** Abdul Wasay (i262566), Ayyan Shehzad (i262638)

## Build

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
```

Compiles with no warnings. Run everything from the project root, because the file paths are relative (`./data`, `./out`).

## Run

Play by hand:

```bash
./last_train
```

Replay the winning test script:

```bash
rm -f out/savegame.txt
./last_train < data/test_win.txt
```

Delete `out/savegame.txt` before a scripted run. If a save exists, the game first asks "Resume? (y/n)".

## Commands

| Command | What it does |
|---|---|
| `move F3-R2` | Move to a connected room |
| `inspect` | Search the room (reveals clue digits) |
| `collect <symbol>` | Pick up an item, e.g. `collect <` |
| `use <symbol>` | Use a carried item, e.g. `use %` |
| `unlock 427` | Open the cabinet in F5-R1 |
| `look`, `map`, `goals`, `help` | Show room, building, objectives, commands |
| `save`, `load`, `quit` | Save, reload, or save and exit |

## Verify determinism

```bash
rm -f out/savegame.txt; ./last_train < data/test_win.txt > /tmp/run1.txt; cp out/game_summary.txt /tmp/summary1.txt
rm -f out/savegame.txt; ./last_train < data/test_win.txt > /tmp/run2.txt
diff /tmp/run1.txt /tmp/run2.txt && diff /tmp/summary1.txt out/game_summary.txt && echo IDENTICAL
```

Two runs with the same input give identical console output and an identical `game_summary.txt`.

## Files

- `data/building.txt`: static ASCII map, read at launch
- `data/initial-state.txt`: starting Energy, Time, Score, flags
- `data/test_win.txt`: scripted winning run (score 480)
- `out/savegame.txt`: saved game (written by `save` / `quit`)
- `out/game_summary.txt`: final report (written on victory or defeat)

## Rule choices

- Energy Packs, the Toolkit and the Token apply their bonus on pickup with no pickup cost.
- Clue digits are found by `inspect`, not collected.
- The Master Key works automatically at the locked door.
- Lift 2 uses an emergency trip unless the fuse is installed and the Lift Pass is held.
- Winning needs the Passenger rescued, the Cat secured and `use ^` at F5-R2.