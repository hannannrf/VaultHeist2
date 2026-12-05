# Test report

Deliverable 2. Group: 25I-3053 and 25I-3056 (Muhammad Areeb), section SE-3D.

The game has three kinds of test. Each one runs from the project folder after a Release build.

| Test | Command | Result on 2026-12-03 |
|---|---|---|
| Unit tests (model) | `bin\Release\EscapeNetworkTests.exe levels` | **109 passed, 0 failed** (Debug and Release) |
| Game self test | `bin\Release\EscapeNetwork.exe --selftest selftest` | **10 / 10 missions valid with 3 stars**, busted run correct, 34 screenshots, exit code 0 |
| Benchmark and evidence | `bin\Release\EscapeNetworkBench.exe levels` | All 10 algorithms finish on graphs up to 4000 vertices and 16000 edges (see [bench_output.md](bench_output.md)) |

The build gives 0 compiler warnings at `/W4 /permissive-` in Debug and Release.

Graphs in the tables are written as `from-to(cost)`, and `a>b` is a one-way street.

## 1. Unit tests: inputs, expected and actual output

### Data structures and graph representations

| Input | Expected | Actual |
|---|---|---|
| MinHeap: six keys pushed out of order | Pops 1, 3, 3, 5, 7, 9 | 1, 3, 3, 5, 7, 9 |
| MinHeap: push (4, 9) then (4, 2) | Equal keys: the smaller value (2) is on top | 2 |
| UnionFind(5): unite(0,1), unite(1,2), then unite(0,2) | First two return true, third returns false; 3 sets remain | true, true, false; 3 |
| Queue push 1,2,3 / Stack push 1,2,3 | Queue front 1 (FIFO); stack top 3 (LIFO) | as expected |
| Undirected 4 vertices: 0-1(4), 0-2(3), 1-2(6), 2-3(2) | 4 edges; degree(2) = 3; street found from both ends; adjacency list of 2 sorted (0, 1, 3); matrix symmetric | as expected |
| Directed 0>1 | findEdge(1,0) = -1; out-degree(0) = 1, in-degree(1) = 1 | as expected |
| addEdge(1,1), addEdge(0,9) | Both refused (-1) | as expected |

### BFS, DFS, components, cycles (mission 1.2)

| Input | Expected | Actual |
|---|---|---|
| 0-1, 0-2, 1-3, 2-3, 3-4, 5-6; start 0 | BFS order 0,1,2,3,4; dist(4) = 3; dist(5) = inf | 0,1,2,3,4; 3; inf |
| same graph | DFS order 0,1,3,2,4 | 0,1,3,2,4 |
| same graph | Both pass `Validator::traversal` (every reachable vertex once, parents are real streets) | PASS |
| BFS result with one vertex listed twice | Validator rejects it | rejected |
| Single vertex | BFS and DFS visit only it | as expected |
| Forest 0-1, 1-2, 3-4 plus isolated 5 | 3 components; no cycle | 3; no cycle |
| 0-1, 1-2, 2-3, 3-1, 3-4 | Cycle found with streets 1-2, 2-3, 3-1 | as expected |
| BFS with `record = false` | No step snapshots | 0 steps |

### Dijkstra (mission 2.1)

| Input | Expected | Actual |
|---|---|---|
| 0-1(2), 1-3(3), 0-2(1), 2-3(3), 0-3(9), 3-5(0); source 0 | dist(3) = 4 via 0,2,3; dist(5) = 4 (zero-cost street); dist(4) = inf, empty path | 4; 0,2,3; 4; inf |
| same | `Validator::shortestPaths`: every path adds up to its distance and no street can still lower one | PASS |
| Directed 0>1(2), 1>2(-1) | Dijkstra refuses (negative street) | refused, `ok = false` |
| Distance changed by hand | Validator rejects it | rejected |

### Bellman-Ford (mission 2.2)

| Input | Expected | Actual |
|---|---|---|
| 0>1(4), 0>2(5), 1>2(-3), 2>3(2) | dist(2) = 1, dist(3) = 3, no negative cycle; passes validator | 1, 3, none, PASS |
| 0>1(1), 1>2(2), 2>3(-4), 3>1(1) | Negative cycle 1,2,3 found (3 districts) | found, 3 districts |
| Same cycle, not reachable from source 0 | Not reported; dist(4) = 1 | not reported; 1 |

### Kruskal and Prim (missions 3.1, 3.2)

| Input | Expected | Actual |
|---|---|---|
| 5 vertices, 8 streets (weights 2–9) | Both give 4 streets with total 16; both pass `Validator::spanningTree` | 16 / 16, PASS |
| All weights equal (4 vertices) | A valid tree of weight 3 | 3, PASS |
| Two separate parts | Spanning forest of 2 streets; `flag = false` (no single tree) | as expected |
| Street set containing a loop | Validator rejects it | rejected |

### Kahn topological sort (mission 4.1)

| Input | Expected | Actual |
|---|---|---|
| DAG 0>2, 1>2, 2>3, 1>3 | Valid order; passes `Validator::topologicalOrder` | PASS |
| Same DAG, player picks 1 first | Order starts with 1 and is still valid | 1, ..., PASS |
| Player picks 2 first (not ready) | Pick ignored; order starts with 0 | 0 |
| Cycle 0>1, 1>2, 2>1 | Cycle reported; only 1 of 3 jobs ordered | flag set, 1 ordered |
| Order with a street going backwards | Validator rejects it | rejected |

### Bipartite check (mission 4.2)

| Input | Expected | Actual |
|---|---|---|
| 4-cycle | Bipartite, valid two-colouring | as expected |
| A tree | Bipartite | as expected |
| Triangle (odd cycle) | Not bipartite; conflict street reported | flag false, badEdge set |

### Bridges and articulation points (mission 5.1)

| Input | Expected | Actual |
|---|---|---|
| Path 0-1-2-3 | 3 bridges, weak districts 1 and 2; passes the removal check | as expected |
| 4-cycle | No bridge, no weak district | none |
| Bowtie (two triangles sharing 2) | Only district 2 is weak; no bridges | as expected |
| Complete graph K4 | Nothing | none |
| Wrong weak-point list | `Validator::weakPoints` rejects it | rejected |
| Chain of 20000 districts | No stack overflow; 19999 bridges, 19998 weak districts | as expected |

### Edmonds-Karp (mission 5.2)

| Input | Expected | Actual |
|---|---|---|
| CLRS textbook network (6 vertices) | Max flow 23 = min-cut capacity 23; more than one augmenting path | 23 = 23 |
| same | `Validator::maxFlow`: capacity, conservation and flow = cut | PASS |
| Flow above a capacity | Validator rejects it | rejected |

### Scoring (PDF section 2.3)

| Input | Expected | Actual |
|---|---|---|
| Optimal cost 14 | Capacity = ceil(1.5 x 14) + 2 = 23 | 23 |
| Route cost = optimal, 0 mistakes | 3 stars | 3 |
| Route within 1.25 x optimal | 2 stars | 2 |
| Route above 1.25 x optimal | 1 star | 1 |
| Two mistakes | At most 1 star | 1 |
| Heat over capacity | 0 stars | 0 |
| Selection mission, 0 / 1 mistakes; invalid result | 3 / 2 / 0 stars | 3 / 2 / 0 |
| Run pressed | At most 1 star | 1 |

### Level files and randomized cross-checks

- **Level files:** all five act files load in campaign order, and each mission's key fact holds:
  - 1.2: 2 areas, and a loop exists.
  - 2.1: cost 14, with no ties at any decision.
  - 2.2: has a negative cycle, and Dijkstra refuses the map.
  - 3.1: MST 39. 3.2: MST 28, all costs distinct.
  - 4.1: valid order; the extra demand makes a cycle.
  - 4.2: a conflict exists.
  - 5.1: 3 bridges and 3 weak districts.
  - 5.2: max flow 15 = min cut 15.
- **Bad level:** a mission missing its source is refused.
- **100 random graphs:**
  - Dijkstra gives the same distances as Bellman-Ford on non-negative graphs.
  - Kruskal and Prim give the same weight.
  - Bridges and weak points agree with brute-force removal.
  - Every max flow equals its min cut.
  - Every random DAG gets a valid order.

## 2. Game self test: every mission played end to end

The self test drives the real `Gameplay` screen. Each action is the same click or button the
player would use. It then builds the result screen and asks the `Validator`.

| Mission | Actions | Result | Stars | Heat | Validator |
|---|---:|---|---:|---|---|
| 1.1 Map the City | 5 | success | 3 | 0 / 6 | answers checked against the graph |
| 1.2 Scout the Districts | 31 | success | 3 | 0 / 6 | PASS (BFS and DFS traversals) |
| 2.1 Fastest Escape | 36 | success | 3 | 14 / 23 | PASS (route cost 14, Dijkstra distances) |
| 2.2 Toll Trap | 38 | success | 3 | 0 / 6 | PASS (loop RMP, TOL, CHK costs -4) |
| 3.1 Build the Tunnel | 22 | success | 3 | 0 / 6 | PASS (6 streets, total 39) |
| 3.2 Power the District | 20 | success | 3 | 0 / 6 | PASS (6 streets, total 28) |
| 4.1 Schedule the Heist | 17 | success | 3 | 0 / 6 | PASS (topological order) |
| 4.2 Crew Assignment | 14 | success | 3 | 0 / 6 | PASS (conflict street FOX-GEM) |
| 5.1 Find the Weak Point | 19 | success | 3 | 0 / 6 | PASS (removal check) |
| 5.2 Escape Capacity | 14 | success | 3 | 0 / 6 | PASS (flow 15 = cut 15) |
| 2.1, only wrong answers | 12 mistakes | busted | 0 | 24 / 23 | not checked (mission ended) |

The self test also builds every generated sound and the music loop: 11 sounds and 1 loop,
298,729 samples at 22,050 Hz. It saves a screenshot of every screen: the menu, instructions,
settings, campaign, one panel from each of the 6 cutscenes, briefings, every mission while in
progress and its result, and the busted screens. A selection is in [screenshots/](screenshots/).

## 3. Edge cases covered

| Case | Where |
|---|---|
| Disconnected graph, unreachable vertices (inf) | BFS, Dijkstra, components tests; mission 1.2 |
| Single vertex | BFS / DFS test |
| Zero-cost and negative streets | Dijkstra (zero, and refusal of negative), Bellman-Ford |
| Negative cycle reachable / not reachable | Bellman-Ford tests |
| Equal weights (ties) | Kruskal / Prim "all-equal" test; MinHeap tie rule |
| Disconnected MST input | Spanning-forest test |
| Directed cycle in a schedule | Kahn test; mission 4.1 twist |
| Odd cycle | Bipartite test; mission 4.2 |
| Very deep DFS (20000-vertex chain) | Bridges test (it uses its own stack, so no recursion limit) |
| Invalid level files (missing source, wrong direction, negative Dijkstra cost, zero capacity) | `LevelManager::checkLevel`, level-file test |
| Player picks that are not ready (Kahn) | Kahn test |

## 4. Bugs found by testing and fixed

1. **Stack overflow in the bridge finder.**
   - Symptom: the benchmark crashed (`0xC00000FD`) on a 4000-vertex chain, because the recursive DFS was too deep.
   - Fix: the search now keeps its own stack of frames, and its steps come out in the same order as before.
   - Guard: the 20000-vertex chain test.
2. **Hidden O(V^2) cost with recording off.**
   - Symptom: BFS took 123 ms on 4000 vertices, because each step still copied the queue for display.
   - Fix: all display-only snapshot work is skipped when `record = false`.
   - Result: BFS now takes 1.7 ms on 4000 vertices, and growth is linear (see the bench table).
3. **Runtime DLLs deleted from the bin folder.** Two programs share one output folder, and MSBuild's incremental clean removed DLLs that one program had copied there. The copy now runs as its own `CopyRuntime` build target after all three programs.
