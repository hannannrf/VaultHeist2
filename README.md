# Vault Heist: The Escape Network

A noir comic heist game about graph algorithms, written in C++20 with SFML 3. The city is a graph:
districts are vertices and streets are edges. Across 5 acts and 10 missions the crew plans a
heist, and each mission runs one algorithm step by step on a fixed city map. When the algorithm
needs a decision, the player makes it.

| Act | Mission | Algorithm |
|---|---|---|
| 1 Casing the City | 1.1 Map the City | Adjacency list, matrix, edge list |
| | 1.2 Scout the Districts | BFS (queue), DFS (stack), components, cycle detection |
| 2 The Getaway | 2.1 Fastest Escape | Dijkstra with a binary min-heap, then drive the route |
| | 2.2 Toll Trap | Bellman-Ford with negative-cycle detection |
| 3 Underground | 3.1 Build the Tunnel | Kruskal with Union-Find |
| | 3.2 Power the District | Prim with a min-heap |
| 4 The Crew | 4.1 Schedule the Heist | Kahn's topological sort |
| | 4.2 Crew Assignment | Bipartite check (BFS two-colouring) |
| 5 Last Stand | 5.1 Find the Weak Point | Bridges and articulation points (low-link) |
| | 5.2 Escape Capacity | Edmonds-Karp maximum flow / minimum cut |

## Build

Requirements:

- Windows 10 or 11 with Visual Studio 2022 or newer (C++ desktop workload)
- CMake 3.24 or newer
- SFML 3.0.x. The build looks in `C:\SFML\SFML-3.0.2` by default. Pass `-DSFML_DIR=<sfml>/lib/cmake/SFML` if SFML is somewhere else.

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
```

With Visual Studio 2022, use `-G "Visual Studio 17 2022"` instead.

The build writes everything to `bin\Release` (or `bin\Debug`):

| Program | What it is |
|---|---|
| `EscapeNetwork.exe` | the game |
| `EscapeNetworkTests.exe` | 109 unit tests for the data structures, algorithms, validator, scoring and level files |
| `EscapeNetworkBench.exe` | times every algorithm on growing random graphs and prints the reference result of each mission |

The build also copies the SFML DLLs, `levels\` and `assets\` next to the programs. The code
compiles with `/W4 /permissive-` and gives 0 warnings in Debug and Release.

## Run

```powershell
bin\Release\EscapeNetwork.exe
```

Run each of these from the project folder:

```powershell
bin\Release\EscapeNetworkTests.exe levels
```

```powershell
bin\Release\EscapeNetworkBench.exe levels
```

The self test plays every mission with correct answers, without a window. It saves a screenshot
of every screen and writes a report:

```powershell
New-Item -ItemType Directory -Force selftest; bin\Release\EscapeNetwork.exe --selftest selftest
```

To record a demo video, the game can play the whole campaign by itself. It saves every frame
and the sound track to a folder, and [FFmpeg](https://ffmpeg.org) joins them into an MP4:

```powershell
New-Item -ItemType Directory -Force demo; bin\Release\EscapeNetwork.exe --demo demo
```

```powershell
ffmpeg -framerate 30 -i demo\f%05d.jpg -i demo\audio.wav -c:v libx264 -pix_fmt yuv420p -c:a aac -shortest VaultHeist_demo.mp4
```

## How to play

| Control | What it does |
|---|---|
| Click a district or street | Answer the current question |
| Answer buttons | Choice questions, Build / Skip (Kruskal), Van A / Van B (bipartite), Submit (multi-select) |
| `STEP` or Space | Show the next algorithm step |
| `AUTO` or A | Play the steps by themselves; stops at every question |
| `RUN` | Solve the current part for you. The mission can then earn at most 1 star |
| `RESTART` or R | Start the mission again |
| Esc | Pause menu: resume, restart, sound, effects, back to the case files |

- **Heat:** a wrong answer adds heat. If heat goes over capacity, the crew is busted.
- **Route capacity:** on the route mission (2.1), capacity is `ceil(1.5 x best cost) + 2`, and every street you drive adds its cost.
- **Stars:** 3 = best answer with no mistakes, 2 = close (route within 1.25 x best, or one mistake), 1 = finished.
- **Colours:** each one has a word or symbol beside it as well:

| Colour | Word or symbol | Meaning |
|---|---|---|
| grey | (none) | unseen |
| blue, dashed street | WAITING | frontier |
| gold | NOW | current |
| teal | DONE | visited |
| green, street with a tick | OK | accepted |
| red, street with an X | X | rejected |

Settings (music, sound and effects volume, mute, reduced motion) are on the main menu. They are
saved to `escape_settings.txt`. Mission progress is saved to `escape_save.txt`.

## Project layout

```
Model/      data structures and algorithms (no SFML): Graph, GraphAlgorithms, Validator,
            ScoreManager, LevelManager, Json, DynArray, Queue, Stack, MinHeap, UnionFind, Rng
Game/       the SFML game: Game, StateManager + Screen, MainMenu, CampaignMap, MissionBriefing,
            Cutscene, Gameplay, ResultScreen, Renderer + AnimationController, StatePanel,
            Effects, AudioManager, ResourceManager, Ui, Theme, Art, Backdrop, Progress, SelfTest
Tests/      unit tests (console)
Bench/      timing and execution evidence (console)
levels/     act1.json ... act5.json, the ten fixed missions
assets/     optional override files (see assets/README.md)
docs/       report, test report, level guide, screenshots, bench output
```

## Notes for the marker

- **Assets:** all art and sound is generated in code: textures, characters, city, cutscenes, sound effects and the music loop. No asset file can go missing. A file placed in `assets\` replaces the generated version; see `assets/README.md`.
- **Fonts:** the game uses Windows system fonts (Impact, Segoe UI Semibold, Courier New Bold, Segoe Print). They are not shipped because their licence does not allow it. A `.ttf` in `assets\fonts\` replaces them.
- **Course rules:**
  - No STL containers: all lists are `DynArray`, `Queue`, `Stack` and `MinHeap` from `Model/`.
  - No global variables and no enums: the code uses `static const int` in classes instead.
- **Two SFML 3 calls use standard types:**
  - `pollEvent()` returns `std::optional`.
  - `SoundBuffer::loadFromSamples` takes the channel map as a `std::vector`, written as `{ sf::SoundChannel::Mono }`.
- **Standard headers used** (listed here in case they need approval):
  - `<string>`: text everywhere.
  - `<fstream>`: level, save and settings files.
  - `<sstream>`: reads a whole level file into one string (`LevelManager.cpp`).
  - `<cmath>`: sin, cos, sqrt and floor for animation, sound and layout.
  - `<cstdint>`: `std::int16_t` audio samples (`AudioManager.cpp`).
  - `<optional>`: only because SFML 3's `pollEvent()` returns it (`Game.cpp`).
  - `<iostream>`: tests and bench only.
- **External library:** SFML 3.0.2 (Graphics, Window, Audio, System). The `Model/` library uses no SFML.
- **More documents:** [docs/REPORT.pdf](docs/REPORT.pdf) (design report, 5 pages; source [docs/REPORT.md](docs/REPORT.md)), [docs/TEST_REPORT.pdf](docs/TEST_REPORT.pdf) (source [docs/TEST_REPORT.md](docs/TEST_REPORT.md)), [docs/ADDING_LEVELS.md](docs/ADDING_LEVELS.md).
