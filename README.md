# Vault Heist: The Escape Network

Deliverable 2 for Design and Analysis of Algorithms. Group: 25I-3053 and 25I-3056 (Muhammad Areeb), section SE-3D.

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

- Windows 10 or 11 with Visual Studio 2022 (17.13 or newer) or Visual Studio 2026, with the "Desktop development with C++" workload
- SFML 3.0.x for Visual C++ 64-bit, unzipped to `C:\SFML\SFML-3.0.2`

### Option A: Visual Studio solution

1. Extract the whole zip first (right-click, **Extract All**). If you open `EscapeNetwork.slnx` from inside the zip, Windows copies only that one file, and Visual Studio marks every project "(not found)".
2. Open `EscapeNetwork.slnx` from the extracted folder in Visual Studio.
3. Choose `Debug` or `Release` and `x64`.
4. Right-click the **Game** project and choose **Set as Startup Project**.
5. Press **F5** (or Ctrl+F5).

If SFML is somewhere else, change one line in `Game\Game.vcxproj` and `Bench\Bench.vcxproj`:

```xml
<SFML_DIR Condition="'$(SFML_DIR)'==''">C:\SFML\SFML-3.0.2</SFML_DIR>
```

The solution has four projects: **Model** (static library, no SFML), **Game**, **Tests** and **Bench**.

### Option B: CMake

CMake 3.24 or newer. Pass `-DSFML_DIR=<sfml>/lib/cmake/SFML` if SFML is not in `C:\SFML\SFML-3.0.2`.

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
```

With Visual Studio 2022, use `-G "Visual Studio 17 2022"` instead.

Both options write the programs to `bin\Release` (or `bin\Debug`):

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

- **The thief:** a small figure walks along every street the algorithm looks at, and along every street you drive.
- **Crew remarks:** now and then, a run of right answers earns a remark from the crew, and a run of wrong ones brings a warning (or the police radio).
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
EscapeNetwork.slnx   Visual Studio solution (Model, Game, Tests, Bench projects)
CMakeLists.txt       CMake build (the same four programs)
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
