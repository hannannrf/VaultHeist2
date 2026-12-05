# Vault Heist: The Escape Network. Design report

Deliverable 2: graph algorithms as an interactive game. C++20, SFML 3.0.2, no game engine.
Group: 25I-3053 and 25I-3056 (Muhammad Areeb), section SE-3D.

## 1. Overview

*Vault Heist: The Escape Network* teaches ten graph algorithms through a noir comic heist. The
city is a graph: districts are vertices, and streets are weighted, optionally one-way, edges.
The campaign has 5 acts with 2 missions each. Every mission runs one algorithm on a fixed,
hand-designed map.

- **Step by step:** the algorithm runs one step at a time, and the player sees its queue, stack, heap or tables change.
- **Decisions:** whenever the algorithm needs a decision, the player makes it. Which district leaves the queue? Build this street or skip it? Which van does this person join?
- **Heat:** a wrong decision adds *heat*. Too much heat and the crew is busted.
- **Result:** when the mission ends, the result screen compares the player's answer with the reference answer computed by the algorithm. It explains why the reference is right and shows the verdict of an independent validator.

The look is a noir graphic novel: ink outlines, halftone dots, yellow caption boxes, rain,
searchlights, police lights, and silhouettes with a rim light. The game feel adds:

- comic wipes between screens;
- screen shake and a red flash on mistakes;
- floating "+N HEAT" text;
- stars that land with a thud;
- a typewriter cutscene for every act.

Everything visual and every sound is generated in code. No asset file can go missing.

## 2. Architecture

The code is split into a **Model** library with no SFML, and a **Game** layer that only draws the
model's results and turns clicks into calls. The algorithms never draw, and the renderer never
runs algorithm logic.

| Module (spec name) | File(s) | Responsibility |
|---|---|---|
| Graph | `Model/Graph.*` | Vertices, edge list, sorted adjacency lists, adjacency matrix, degrees |
| GraphAlgorithms | `Model/GraphAlgorithms.*` | The 10 algorithms. Each returns an `AlgoResult` with a list of `AlgoStep` snapshots |
| Validator | `Model/Validator.*` | Independent correctness checks: traversal, route, shortest paths, spanning tree, topological order, two-colouring, conflict edge, negative cycle, weak points, max flow / min cut |
| ScoreManager | `Model/ScoreManager.*` | Heat, capacity, mistakes, the Run penalty, stars |
| LevelManager | `Model/LevelManager.*`, `Model/Json.*`, `levels/*.json` | Loads the act files and checks each map against its algorithm's rules |
| Game | `Game/Game.*`, `Game/main.cpp` | Window, letterboxed 1280 x 720 view, main loop (`sf::Clock`, dt clamped to 0.05 s), shared parts |
| GameState / StateManager | `Game/Screen.h`, `Game/StateManager.*` | Owns the current screen and changes screens behind a comic wipe |
| MainMenu, CampaignMap, MissionBriefing, Gameplay, Cutscene | `Game/*.cpp` | The screens. The result view is `ResultScreen` |
| Renderer, AnimationController | `Game/Renderer.*` | Draws a `Scene` (marks, badges, picks, hover) of any graph in any box; eases colours, grows accepted streets, pops districts |
| StatePanel | `Game/StatePanel.*` | Queue / stack / heap chips, per-district values, the three representations on 1.1 |
| AudioManager | `Game/AudioManager.*` | Synthesizes 11 sound effects and a music loop into `sf::SoundBuffer`; volume, mute, settings file |
| ResourceManager | `Game/ResourceManager.*` | Fonts (asset override or Windows fallback), generated halftone and grain textures |
| Support | `Theme.h`, `Ui.*`, `Effects.*`, `Art.*`, `Backdrop.*`, `Progress.*`, `SelfTest.cpp` | Colours, comic widgets, juice, silhouettes, parallax city, save file, automated screenshots |

**Step snapshots.** Every algorithm takes a `record` flag. With recording on, it pushes an
`AlgoStep` after each meaningful action. A step holds:

- a mark per vertex and per edge (unseen, frontier, current, done, accepted, rejected);
- per-vertex values (distance, visit number, set, in-degree, crew, disc/low) and per-edge flow;
- the data structure's contents (queue, stack, heap with keys, or sorted streets);
- a plain-English note;
- optionally a question for the player and *every* correct answer.

`Gameplay` simply walks this list. With recording off (benchmarks), no snapshot work is done at
all (section 6).

**Player choices that change the run.** Kahn's algorithm accepts *any* ready job. To follow the
player, `kahn(graph, picks)` takes the jobs picked so far. After each correct pick the game
re-runs it with one more pick, so every valid order can be played. The other algorithms have a
unique correct answer at each question; the levels are designed with no ties (a unit test
checks this for Dijkstra).

**Course rules.**

- No STL containers: `DynArray`, `Queue`, `Stack`, `MinHeap` and `UnionFind` are our own.
- No global variables: every shared object is owned by `Game` and reached through it.
- No enums: the code uses `static const int` in classes.
- No `auto` and no ternary operator.

## 3. Data structures

| Structure | Implementation | Used by |
|---|---|---|
| Dynamic array | `DynArray<T>`: doubling growth, amortised O(1) push | everywhere |
| Queue | circular buffer, O(1) enqueue / dequeue | BFS, bipartite colouring, Edmonds-Karp search |
| Stack | array, O(1) push / pop | DFS, the bridge finder's frames |
| Binary min-heap | `MinHeap` of (key, value); ties broken by the smaller value so runs are deterministic; O(log n) push / pop | Dijkstra, Prim |
| Union-Find | path compression + union by rank, near O(1) | Kruskal, spanning-tree validation |
| Adjacency list | per-vertex `DynArray<Link>` sorted by neighbour id | all traversals |
| Adjacency matrix | built on demand, V x V edge ids | mission 1.1, representation panel |
| Edge list | the graph's edge array | Kruskal (merge sort by cost, O(E log E)) |

## 4. Algorithms and how each mission uses them

V = vertices, E = edges.

| Mission | Algorithm | Complexity | What the player does | Independent check |
|---|---|---|---|---|
| 1.1 | Representations | list O(V+E) space; matrix O(V²) | Find neighbours, find the busiest district, name the representation | Graph's own degree and lists |
| 1.2 | BFS / DFS / components / cycle | O(V+E) each | Click the queue front (BFS) and the stack top (DFS), count areas, click a loop street | `traversal`: each reachable vertex once, parents are real streets |
| 2.1 | Dijkstra, binary heap | O((V+E) log V) | Pick the heap minimum each round, then drive the route; each street adds its cost as heat | `shortestPaths` (paths add up, nothing relaxable) + `route` |
| 2.2 | Bellman-Ford | O(VE) | Choose Bellman-Ford over Dijkstra, then find the street that still relaxes after V-1 passes | `negativeCycle`: the loop exists and costs < 0 |
| 3.1 | Kruskal + Union-Find | O(E log E) | Build or skip each street in cost order | `spanningTree`: V-1 streets, connected, no loop, total |
| 3.2 | Prim, lazy heap | O(E log E) | Pick the cheapest street leaving the tree | `spanningTree` |
| 4.1 | Kahn | O(V+E) | Pick any ready job; then decide if a new demand still allows an order | `topologicalOrder` |
| 4.2 | Bipartite BFS colouring | O(V+E) | Choose Van A / Van B for each person reached, then click the conflict street | `bipartiteConflict` |
| 5.1 | Bridges / articulation (Tarjan low-link) | O(V+E) | Watch disc/low being filled in, then mark every weak district and bridge | `weakPoints`: removing each raises the component count, removing anything else does not |
| 5.2 | Edmonds-Karp | O(VE²) | Click the bottleneck street of each shortest augmenting path | `maxFlow`: capacity, conservation, flow = cut capacity |

**Implementation notes.**

- **Dijkstra** refuses a graph with a negative street. Mission 2.2 makes that point: the player must choose Bellman-Ford.
- **Bellman-Ford** stops early when a pass changes nothing. If one more pass can still relax a street, it walks parent links V times to land on the cycle, then extracts it.
- **Prim** handles forests: it restarts from the next unreached vertex and reports a spanning forest.
- **The bridge finder** keeps its own stack of frames rather than recursing. A 20000-vertex chain runs without overflowing the call stack, and its steps come out in the same order as the recursive version.
- **Edmonds-Karp** keeps incoming-street lists so the search can walk residual (reverse) streets. After the last search, the vertices it reached form the source side of a minimum cut.

## 5. Game design

**Screens.**

- Main menu: start, how to play with the colour legend, settings, exit.
- Campaign map: a detective's pin board. Ten case files are joined by red string, each marked LOCKED, OPEN or CLEARED with its best stars.
- Mission briefing: three comic panels slide in. The planner gives the mission, a preview shows the map, and a third panel gives the idea and the rules.
- Gameplay.
- Result view: stars, heat, mistakes, your answer, the reference answer, why, and the validator's verdict.
- Act cutscenes and an ending.

All screens use a 1280 x 720 virtual layout. Resizing the window scales it with letterbox bars,
and mouse positions are mapped back through the view.

**The level screen.**

- Heads-up bar: mission, part dots, mistakes, heat bar with quarter ticks.
- City map (840 x 540).
- Orders card: the current question or step note, plus answer buttons.
- State panel.
- Police scanner: a radio-style log of every step and every right or wrong answer.
- Control bar: STEP, AUTO (pauses at every question), RUN (solves the current part and caps the mission at 1 star), RESTART, PAUSE.
- The thief: a small figure with a loot bag walks along each street the algorithm looks at, and along each street the player drives on 2.1.
- Crew remarks: a run of right answers sometimes earns praise from the planner or the driver, and two or more wrong answers in a row may bring a warning or the police radio. Remarks are rare, never repeat back to back, and are placed so they do not cover the district in play.

**Visual conventions.** They follow the PDF:

| Mark | Colour | Second cue |
|---|---|---|
| Unseen | grey | (none) |
| Frontier | blue | "WAITING" tag; dashed, moving street |
| Current | gold | "NOW" tag; thick street, pulsing glow |
| Visited | teal | "DONE" tag |
| Accepted | green | "OK" tag; the street grows in, then shows a tick |
| Rejected | red | "X" tag; the street shows an X |

- **Never colour alone:** every colour has a word or a symbol beside it.
- **Arrowheads** show one-way streets.
- **Values** appear as badges next to districts: distance, visit number, crew, in-degree, set, disc/low.
- **Max flow** shows flow / capacity on each street.
- **Colour changes ease** over about a quarter second, so a change is seen rather than swapped.

**Scoring** (`ScoreManager`, PDF section 2.3):

- **Route mission:** heat capacity = ceil(1.5 x optimal cost) + 2, and driving a street adds its cost.
- **Other missions:** capacity = allowed mistakes x penalty.
- **Stars:**
  - 3 = valid, optimal and no mistakes;
  - 2 = route within 1.25 x optimal with at most one mistake (other missions: one mistake);
  - 1 = finished;
  - 0 = invalid or busted.
- **RUN** caps the mission at 1 star.

**Cutscenes.** Each act opens with three full-screen comic panels, and a fourth sequence plays
after the final mission. Each panel has:

- a slow camera push (zoom and drift through an `sf::View`);
- a fade through black;
- a narrator caption box or a speech bubble with typewriter text and a typing sound;
- SKIP and click-to-advance.

Panels advance by themselves once the text is complete. The scenes (city, crew room, map table,
vault door, getaway car, police) are drawn from shapes.

**Audio.** `AudioManager` writes waveforms (sine, square, saw, triangle, filtered noise, with
envelopes) into `sf::SoundBuffer`s at start-up:

- clicks, steps, a two-note "good" sound, a falling "wrong" sound, a whoosh for wipes, star thuds, a two-tone siren, a police-radio squelch, win and bust stings, and typewriter ticks;
- a 9.6 s noir jazz loop: walking bass in D minor, brushed snare, ride, chord pads, a muted-horn phrase and a rain bed.

The music is quieter during missions. Settings cover music and effect volume, mute, and an
effects switch for reduced motion; they are saved to a file. Any sound can be replaced by a
file in `assets/audio`.

## 6. Testing and performance

- **Unit tests:** 109, all passing in Debug and Release. They cover every data structure, every algorithm on hand-checked inputs, every validator (including rejecting wrong answers), the scoring rules, every level file's known answers, and 100 random graphs cross-checked between algorithms (Dijkstra against Bellman-Ford, Kruskal against Prim, bridges against brute-force removal, flow against cut).
- **Self test:** `--selftest` drives the real game screens with correct clicks for all ten missions and saves screenshots. All ten finish valid with 3 stars. A deliberately failed run ends busted with 0 stars.
- **Details:** see [TEST_REPORT.md](TEST_REPORT.md).

Timings from `EscapeNetworkBench` (Release, microseconds per run, recording off). The graphs
are random and connected, with about 4 edges per vertex; Kahn and Edmonds-Karp use random DAGs.

| Algorithm | V=250 | V=500 | V=1000 | V=2000 | V=4000 |
|---|---:|---:|---:|---:|---:|
| BFS | 116 | 244 | 487 | 1036 | 2195 |
| DFS | 271 | 491 | 1060 | 2195 | 5752 |
| Dijkstra (heap) | 644 | 1202 | 2908 | 5016 | 10807 |
| Bellman-Ford | 1070 | 4586 | 10092 | 38266 | 235233 |
| Kruskal + Union-Find | 484 | 1201 | 2716 | 4205 | 10433 |
| Prim (heap) | 381 | 978 | 1973 | 4165 | 9547 |
| Kahn | 97 | 174 | 321 | 739 | 1674 |
| Bipartite | 19 | 61 | 78 | 89 | 185 |
| Bridges / articulation | 359 | 701 | 1038 | 2098 | 4442 |
| Edmonds-Karp | 260 | 323 | 943 | 6789 | 8160 |

**Reading the table:**

- **Near-linear algorithms:** the O(V+E) and O((V+E) log V) algorithms roughly double when the size doubles.
- **Bellman-Ford:** grows much faster, as O(VE) predicts, although the early stop keeps it below the worst case.
- **Bipartite:** stops at the first odd cycle, which a random graph has almost at once.
- **Edmonds-Karp:** its time depends on how many augmenting paths the graph needs, not only on its size.

The first version of this table showed BFS at 123 ms for V=4000. The cause was display
snapshots (queue copies) still being made with recording off, which made each run quadratic.
Skipping them gave the linear figures above. That is the reason the benchmark exists.

## 7. Limitations and future work

- **Fonts:** fonts come from Windows; their licences do not allow shipping them. A free font can be dropped into `assets/fonts`.
- **Campaign size:** the campaign board is laid out for exactly 10 missions. Missions can be added to the act files, but the board layout would need extending.
- **Choice of answer:** only Kahn accepts a choice among several right answers (any ready job). Tie-free maps make the other algorithms unambiguous.
- **Hand testing:** the game was checked by the automated self test and by starting the window. A full hand play-through on another machine is still worth doing before submission.
