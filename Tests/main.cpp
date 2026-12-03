// Unit tests for the model: containers, graph, all ten algorithms, the validator,
// scoring and the ten level files. No SFML here. Exit code 0 means every check passed.
#include <iostream>
#include <string>
#include "../Model/DynArray.h"
#include "../Model/Graph.h"
#include "../Model/GraphAlgorithms.h"
#include "../Model/LevelManager.h"
#include "../Model/MinHeap.h"
#include "../Model/Queue.h"
#include "../Model/Rng.h"
#include "../Model/ScoreManager.h"
#include "../Model/Stack.h"
#include "../Model/UnionFind.h"
#include "../Model/Validator.h"

using namespace std;

class Tester {
public:
    int passed;
    int failed;
    string section;

    Tester() {
        passed = 0;
        failed = 0;
    }

    void begin(const string& name) {
        section = name;
        cout << "\n[" << name << "]\n";
    }

    void check(bool condition, const string& name) {
        if (condition) {
            passed++;
            cout << "  pass  " << name << "\n";
        } else {
            failed++;
            cout << "  FAIL  " << name << "\n";
        }
    }

    // Builds a graph from (from, to, weight) triples. Vertex labels are "0", "1", ...
    static Graph make(int count, bool directed, const int* data, int triples) {
        Graph graph;
        graph.setDirected(directed);
        for (int i = 0; i < count; i++) {
            graph.addVertex(to_string(i), "V" + to_string(i), 0, 0);
        }
        for (int i = 0; i < triples; i++) {
            graph.addEdge(data[3 * i], data[3 * i + 1], data[3 * i + 2], data[3 * i + 2]);
        }
        return graph;
    }

    static bool sameArray(const DynArray<int>& a, const int* expected, int count) {
        if (a.size() != count) {
            return false;
        }
        for (int i = 0; i < count; i++) {
            if (a[i] != expected[i]) {
                return false;
            }
        }
        return true;
    }
};

void testContainers(Tester& t) {
    t.begin("Containers");
    MinHeap heap;
    int keys[] = { 7, 3, 9, 1, 5, 3 };
    for (int i = 0; i < 6; i++) {
        heap.push(keys[i], i);
    }
    int key;
    int value;
    DynArray<int> out;
    while (!heap.empty()) {
        heap.pop(key, value);
        out.push(key);
    }
    int sorted[] = { 1, 3, 3, 5, 7, 9 };
    t.check(Tester::sameArray(out, sorted, 6), "MinHeap pops keys in increasing order");

    heap.push(4, 9);
    heap.push(4, 2);
    t.check(heap.topValue() == 2, "MinHeap breaks equal keys by the smaller value");

    UnionFind sets(5);
    t.check(sets.unite(0, 1) && sets.unite(1, 2), "UnionFind joins separate sets");
    t.check(!sets.unite(0, 2), "UnionFind refuses to join a set with itself");
    t.check(sets.setCount() == 3, "UnionFind counts sets");

    Queue<int> queue;
    queue.enqueue(1);
    queue.enqueue(2);
    queue.enqueue(3);
    int front[] = { 1, 2, 3 };
    t.check(Tester::sameArray(queue.items(), front, 3) && queue.peek() == 1, "Queue keeps first-in-first-out order");

    Stack<int> stack;
    stack.push(1);
    stack.push(2);
    stack.push(3);
    int top[] = { 3, 2, 1 };
    t.check(Tester::sameArray(stack.items(), top, 3) && stack.peek() == 3, "Stack keeps last-in-first-out order");
}

void testGraph(Tester& t) {
    t.begin("Graph representations");
    int data[] = { 0, 1, 4, 0, 2, 3, 1, 2, 6, 2, 3, 2 };
    Graph g = Tester::make(4, false, data, 4);
    t.check(g.vertexCount() == 4 && g.edgeCount() == 4, "edge list has every street once");
    t.check(g.degree(2) == 3 && g.degree(3) == 1, "undirected degree counts both directions");
    t.check(g.findEdge(1, 0) == 0 && g.findEdge(0, 1) == 0, "undirected street is found from both ends");
    t.check(g.links(2)[0].to == 0 && g.links(2)[1].to == 1 && g.links(2)[2].to == 3, "adjacency lists are sorted by neighbour");
    DynArray<DynArray<int>> grid = g.matrix();
    t.check(grid[0][1] == 0 && grid[1][0] == 0 && grid[0][3] == -1, "adjacency matrix is symmetric for two-way streets");

    Graph d = Tester::make(3, true, data, 1);
    t.check(d.findEdge(0, 1) == 0 && d.findEdge(1, 0) == -1, "directed street keeps its direction");
    t.check(d.degree(0) == 1 && d.inDegree(1) == 1 && d.degree(1) == 0, "directed in- and out-degree");
    t.check(g.addEdge(1, 1, 5, 0) == -1 && g.addEdge(0, 9, 5, 0) == -1, "self-loops and unknown ends are refused");
}

void testTraversal(Tester& t) {
    t.begin("BFS and DFS");
    string reason;
    // 0-1, 0-2, 1-3, 2-3, 3-4  plus a separate pair 5-6
    int data[] = { 0, 1, 1, 0, 2, 1, 1, 3, 1, 2, 3, 1, 3, 4, 1, 5, 6, 1 };
    Graph g = Tester::make(7, false, data, 6);

    AlgoResult bfs = GraphAlgorithms::bfs(g, 0);
    int bfsOrder[] = { 0, 1, 2, 3, 4 };
    t.check(Tester::sameArray(bfs.order, bfsOrder, 5), "BFS visits by layers (0, 1, 2, 3, 4)");
    t.check(bfs.dist[4] == 3 && bfs.dist[5] == GraphAlgorithms::INF, "BFS edge counts; unreachable stays inf");
    t.check(Validator::traversal(g, 0, bfs, reason), "BFS passes the traversal validator (disconnected graph)");

    AlgoResult dfs = GraphAlgorithms::dfs(g, 0);
    int dfsOrder[] = { 0, 1, 3, 2, 4 };
    t.check(Tester::sameArray(dfs.order, dfsOrder, 5), "DFS goes deep first (0, 1, 3, 2, 4)");
    t.check(Validator::traversal(g, 0, dfs, reason), "DFS passes the traversal validator");

    Graph single = Tester::make(1, false, data, 0);
    AlgoResult one = GraphAlgorithms::bfs(single, 0);
    AlgoResult oneDfs = GraphAlgorithms::dfs(single, 0);
    t.check(one.order.size() == 1 && oneDfs.order.size() == 1, "single vertex: BFS and DFS visit only it");

    // The validator must reject a broken result.
    AlgoResult broken = bfs;
    broken.order.push(1);
    t.check(!Validator::traversal(g, 0, broken, reason), "validator rejects a district visited twice");

    bool asked = false;
    for (int i = 0; i < bfs.steps.size(); i++) {
        if (bfs.steps[i].ask == Ask::PICK_VERTEX && bfs.steps[i].answers.size() == 1) {
            asked = true;
        }
    }
    t.check(asked && bfs.steps.size() > 5, "BFS records intermediate states and player questions");
    t.check(GraphAlgorithms::bfs(g, 0, false).steps.empty(), "recording can be switched off");
}

void testComponentsAndCycles(Tester& t) {
    t.begin("Components and cycle detection");
    int forest[] = { 0, 1, 1, 1, 2, 1, 3, 4, 1 };
    Graph trees = Tester::make(6, false, forest, 3);
    AlgoResult parts = GraphAlgorithms::components(trees);
    t.check(parts.total == 3, "three components (0-1-2, 3-4, 5)");
    t.check(parts.group[0] == parts.group[2] && parts.group[3] != parts.group[0], "component labels group the right districts");
    t.check(!GraphAlgorithms::undirectedCycle(trees).flag, "forest has no cycle");

    int loop[] = { 0, 1, 1, 1, 2, 1, 2, 3, 1, 3, 1, 1, 3, 4, 1 };
    Graph cyc = Tester::make(5, false, loop, 5);
    AlgoResult cycle = GraphAlgorithms::undirectedCycle(cyc);
    t.check(cycle.flag && cycle.edges.size() == 3, "cycle 1-2-3 found with its three streets");
    t.check(cycle.vertices.contains(1) && cycle.vertices.contains(2) && cycle.vertices.contains(3), "cycle vertices reported");
}

void testDijkstra(Tester& t) {
    t.begin("Dijkstra");
    string reason;
    // Several candidate paths to 3: 0-1-3 = 5, 0-2-3 = 4 (best), 0-3 = 9. Vertex 4 unreachable.
    int data[] = { 0, 1, 2, 1, 3, 3, 0, 2, 1, 2, 3, 3, 0, 3, 9, 3, 5, 0 };
    Graph g = Tester::make(6, false, data, 6);
    AlgoResult r = GraphAlgorithms::dijkstra(g, 0);
    t.check(r.ok && r.dist[3] == 4, "picks the cheapest of several paths");
    t.check(r.dist[5] == 4, "zero-weight street keeps the same cost");
    t.check(r.dist[4] == GraphAlgorithms::INF && GraphAlgorithms::pathTo(r, 4).empty(), "unreachable district stays inf");
    int path[] = { 0, 2, 3 };
    t.check(Tester::sameArray(GraphAlgorithms::pathTo(r, 3), path, 3), "path reconstructed through parents");
    t.check(Validator::shortestPaths(g, 0, r, reason), "passes the shortest-path validator");

    int negative[] = { 0, 1, 2, 1, 2, -1 };
    Graph bad = Tester::make(3, true, negative, 2);
    AlgoResult refused = GraphAlgorithms::dijkstra(bad, 0);
    t.check(!refused.ok, "refuses a graph with a negative street");

    AlgoResult wrong = r;
    wrong.dist[3] = 3;
    t.check(!Validator::shortestPaths(g, 0, wrong, reason), "validator rejects a distance that does not match its path");
}

void testBellmanFord(Tester& t) {
    t.begin("Bellman-Ford");
    string reason;
    // Negative street, no negative cycle: 0->1 (4), 0->2 (5), 1->2 (-3), 2->3 (2)
    int data[] = { 0, 1, 4, 0, 2, 5, 1, 2, -3, 2, 3, 2 };
    Graph g = Tester::make(4, true, data, 4);
    AlgoResult r = GraphAlgorithms::bellmanFord(g, 0);
    t.check(!r.flag && r.dist[2] == 1 && r.dist[3] == 3, "negative street handled (dist 2 = 1, dist 3 = 3)");
    t.check(Validator::shortestPaths(g, 0, r, reason), "passes the shortest-path validator");

    // Reachable negative cycle 1 -> 2 -> 3 -> 1 (total -1).
    int cyc[] = { 0, 1, 1, 1, 2, 2, 2, 3, -4, 3, 1, 1 };
    Graph reach = Tester::make(4, true, cyc, 4);
    AlgoResult found = GraphAlgorithms::bellmanFord(reach, 0);
    t.check(found.flag && found.vertices.size() == 3, "reachable negative cycle detected (3 districts)");

    // The same cycle cannot be reached from 0.
    int away[] = { 0, 4, 1, 1, 2, 2, 2, 3, -4, 3, 1, 1 };
    Graph unreachable = Tester::make(5, true, away, 4);
    AlgoResult safe = GraphAlgorithms::bellmanFord(unreachable, 0);
    t.check(!safe.flag && safe.dist[4] == 1, "unreachable negative cycle is not reported");
}

void testSpanningTrees(Tester& t) {
    t.begin("Kruskal and Prim");
    string reason;
    // Classic 5-vertex graph with two equal weights.
    int data[] = { 0, 1, 2, 0, 3, 6, 1, 2, 3, 1, 3, 8, 1, 4, 5, 2, 4, 7, 3, 4, 9, 0, 2, 3 };
    Graph g = Tester::make(5, false, data, 8);
    AlgoResult k = GraphAlgorithms::kruskal(g);
    AlgoResult p = GraphAlgorithms::prim(g, 0);
    t.check(k.flag && k.edges.size() == 4, "Kruskal gives V - 1 streets");
    t.check(k.total == 16 && p.total == 16, "Kruskal and Prim agree on weight 16");
    t.check(Validator::spanningTree(g, k.edges, k.total, reason), "Kruskal passes the spanning-tree validator");
    t.check(Validator::spanningTree(g, p.edges, p.total, reason), "Prim passes the spanning-tree validator");

    int equal[] = { 0, 1, 1, 1, 2, 1, 2, 0, 1, 2, 3, 1 };
    Graph flat = Tester::make(4, false, equal, 4);
    AlgoResult ke = GraphAlgorithms::kruskal(flat);
    AlgoResult pe = GraphAlgorithms::prim(flat, 0);
    t.check(ke.total == 3 && pe.total == 3 && Validator::spanningTree(flat, ke.edges, 3, reason), "all-equal weights still give a valid tree");

    int split[] = { 0, 1, 1, 2, 3, 1 };
    Graph apart = Tester::make(4, false, split, 2);
    AlgoResult forest = GraphAlgorithms::kruskal(apart);
    AlgoResult primForest = GraphAlgorithms::prim(apart, 0);
    t.check(!forest.flag && forest.edges.size() == 2 && !primForest.flag && primForest.edges.size() == 2,
            "disconnected map gives a spanning forest and says so");

    DynArray<int> loop;
    loop.push(0);
    loop.push(1);
    loop.push(2);
    t.check(!Validator::spanningTree(flat, loop, 3, reason), "validator rejects a set of streets with a loop");
}

void testTopological(Tester& t) {
    t.begin("Kahn topological sort");
    string reason;
    int data[] = { 0, 2, 1, 1, 2, 1, 2, 3, 1, 1, 3, 1 };
    Graph dag = Tester::make(4, true, data, 4);
    DynArray<int> none;
    AlgoResult r = GraphAlgorithms::kahn(dag, none);
    t.check(!r.flag && Validator::topologicalOrder(dag, r.order, reason), "DAG gives a valid order");

    DynArray<int> picks;
    picks.push(1);
    AlgoResult other = GraphAlgorithms::kahn(dag, picks);
    t.check(other.order[0] == 1 && Validator::topologicalOrder(dag, other.order, reason), "a different valid order follows the player's pick");

    DynArray<int> notReady;
    notReady.push(3);
    AlgoResult ignored = GraphAlgorithms::kahn(dag, notReady);
    t.check(ignored.order[0] == 0, "a pick that is not ready is ignored");

    int cyc[] = { 0, 1, 1, 1, 2, 1, 2, 1, 1 };
    Graph loop = Tester::make(3, true, cyc, 3);
    AlgoResult blocked = GraphAlgorithms::kahn(loop, none);
    t.check(blocked.flag && blocked.order.size() == 1, "directed cycle detected: only 1 of 3 jobs ordered");

    DynArray<int> backwards;
    backwards.push(3);
    backwards.push(2);
    backwards.push(1);
    backwards.push(0);
    t.check(!Validator::topologicalOrder(dag, backwards, reason), "validator rejects an order that breaks a street");
}

void testBipartite(Tester& t) {
    t.begin("Bipartite check");
    string reason;
    int even[] = { 0, 1, 1, 1, 2, 1, 2, 3, 1, 3, 0, 1 };
    Graph square = Tester::make(4, false, even, 4);
    AlgoResult r = GraphAlgorithms::bipartite(square);
    t.check(r.flag && Validator::twoColouring(square, r.group, reason), "even cycle is bipartite with a valid colouring");

    int tree[] = { 0, 1, 1, 0, 2, 1, 2, 3, 1 };
    Graph branches = Tester::make(4, false, tree, 3);
    t.check(GraphAlgorithms::bipartite(branches).flag, "a tree is bipartite");

    int odd[] = { 0, 1, 1, 1, 2, 1, 2, 0, 1 };
    Graph triangle = Tester::make(3, false, odd, 3);
    AlgoResult bad = GraphAlgorithms::bipartite(triangle);
    t.check(!bad.flag && bad.badEdge != -1, "odd cycle is not bipartite and the conflict street is reported");
}

void testBridges(Tester& t) {
    t.begin("Bridges and articulation points");
    string reason;
    int line[] = { 0, 1, 1, 1, 2, 1, 2, 3, 1 };
    Graph path = Tester::make(4, false, line, 3);
    AlgoResult r = GraphAlgorithms::bridges(path);
    t.check(r.edges.size() == 3 && r.vertices.size() == 2, "path graph: every street is a bridge, inner districts are weak");
    t.check(Validator::weakPoints(path, r.edges, r.vertices, reason), "path graph passes the removal check");

    int ring[] = { 0, 1, 1, 1, 2, 1, 2, 3, 1, 3, 0, 1 };
    Graph cycle = Tester::make(4, false, ring, 4);
    AlgoResult none = GraphAlgorithms::bridges(cycle);
    t.check(none.edges.empty() && none.vertices.empty(), "simple cycle has no bridge and no weak point");

    // Two triangles sharing district 2 (a bowtie): 2 is the only weak point, no bridges.
    int bow[] = { 0, 1, 1, 1, 2, 1, 2, 0, 1, 2, 3, 1, 3, 4, 1, 4, 2, 1 };
    Graph bowtie = Tester::make(5, false, bow, 6);
    AlgoResult b = GraphAlgorithms::bridges(bowtie);
    t.check(b.edges.empty() && b.vertices.size() == 1 && b.vertices[0] == 2, "bowtie: only the shared district is weak");
    t.check(Validator::weakPoints(bowtie, b.edges, b.vertices, reason), "bowtie passes the removal check");

    int full[] = { 0, 1, 1, 1, 2, 1, 2, 3, 1, 3, 0, 1, 0, 2, 1, 1, 3, 1 };
    Graph k4 = Tester::make(4, false, full, 6);
    AlgoResult solid = GraphAlgorithms::bridges(k4);
    t.check(solid.vertices.empty() && solid.edges.empty(), "complete graph has no cut vertex");

    DynArray<int> wrongPoints;
    wrongPoints.push(0);
    t.check(!Validator::weakPoints(path, r.edges, wrongPoints, reason), "validator rejects a wrong weak-point list");

    // A 20000-district chain: the search must not run out of call stack (it uses its own stack).
    Graph chain;
    for (int i = 0; i < 20000; i++) {
        chain.addVertex("C", "Chain", 0, 0);
        if (i > 0) {
            chain.addEdge(i - 1, i, 1, 1);
        }
    }
    AlgoResult longRun = GraphAlgorithms::bridges(chain, false);
    t.check(longRun.edges.size() == 19999 && longRun.vertices.size() == 19998, "20000-district chain: no stack overflow, all bridges found");
}

void testMaxFlow(Tester& t) {
    t.begin("Edmonds-Karp maximum flow");
    string reason;
    // CLRS network, max flow 23.
    int data[] = { 0, 1, 16, 0, 2, 13, 2, 1, 4, 1, 3, 12, 3, 2, 9, 2, 4, 14, 4, 3, 7, 3, 5, 20, 4, 5, 4 };
    Graph g = Tester::make(6, true, data, 9);
    AlgoResult r = GraphAlgorithms::edmondsKarp(g, 0, 5);
    t.check(r.total == 23, "max flow is 23 on the textbook network");
    t.check(r.flag && r.cutCapacity == 23, "max flow equals min-cut capacity");
    t.check(Validator::maxFlow(g, 0, 5, r.flow, r.total, r.vertices, reason), "capacity, conservation and cut checks pass");

    int augments = 0;
    for (int i = 0; i < r.steps.size(); i++) {
        if (r.steps[i].ask == Ask::PICK_EDGE) {
            augments++;
        }
    }
    t.check(augments >= 2, "several augmenting paths were needed");

    DynArray<int> tooMuch = r.flow;
    tooMuch[0] = 99;
    t.check(!Validator::maxFlow(g, 0, 5, tooMuch, r.total, r.vertices, reason), "validator rejects a flow over capacity");
}

void testScore(Tester& t) {
    t.begin("ScoreManager");
    t.check(ScoreManager::routeCapacity(14) == 23 && ScoreManager::routeCapacity(5) == 10, "heat capacity = ceil(1.5 x cost) + 2");
    ScoreManager s;
    s.startRoute(14, 2);
    t.check(s.stars(true, 14) == 3, "optimal route with no mistakes: 3 stars");
    t.check(s.stars(true, 17) == 2, "within 1.25 x optimal: 2 stars");
    t.check(s.stars(true, 18) == 1, "above 1.25 x optimal: 1 star");
    s.addMistake();
    s.addMistake();
    t.check(s.stars(true, 14) == 1, "two mistakes: at most 1 star");
    s.addTravel(30);
    t.check(s.exhausted() && s.stars(true, 14) == 0, "heat over capacity: 0 stars");

    ScoreManager pick;
    pick.startSelection(3, 2);
    t.check(pick.capacity() == 6 && pick.stars(true, 0) == 3, "selection level: 3 stars without mistakes");
    pick.addMistake();
    t.check(pick.stars(true, 0) == 2 && pick.stars(false, 0) == 0, "one mistake: 2 stars; invalid result: 0");
    pick.markAssisted();
    t.check(pick.stars(true, 0) == 1, "pressing Run caps the level at 1 star");
}

void testLevels(Tester& t, const string& folder) {
    t.begin("Level files");
    string reason;
    LevelManager manager;
    string error;
    bool loaded = manager.loadFolder(folder, error);
    t.check(loaded, "all five act files load");
    if (!loaded) {
        cout << "        " << error << "\n";
        return;
    }
    t.check(manager.count() == 10, "ten missions");
    const char* ids[] = { "1.1", "1.2", "2.1", "2.2", "3.1", "3.2", "4.1", "4.2", "5.1", "5.2" };
    for (int i = 0; i < 10; i++) {
        t.check(manager.find(ids[i]) == i, string("mission ") + ids[i] + " is in campaign order");
    }

    const Level& scout = manager.level(1);
    AlgoResult parts = GraphAlgorithms::components(scout.graph);
    t.check(parts.total == 2, "1.2: the city splits into 2 areas");
    t.check(Validator::traversal(scout.graph, scout.source, GraphAlgorithms::bfs(scout.graph, scout.source), reason) &&
            Validator::traversal(scout.graph, scout.source, GraphAlgorithms::dfs(scout.graph, scout.source), reason),
            "1.2: BFS and DFS from the Vault validate");
    t.check(GraphAlgorithms::undirectedCycle(scout.graph).flag, "1.2: there is a loop to find");

    const Level& fast = manager.level(2);
    AlgoResult d = GraphAlgorithms::dijkstra(fast.graph, fast.source);
    t.check(d.dist[fast.target] == 14 && Validator::shortestPaths(fast.graph, fast.source, d, reason), "2.1: cheapest route costs 14 and validates");
    // Every Dijkstra question must have one clear answer: no tie for the smallest cost.
    bool clear = true;
    for (int i = 0; i < d.steps.size(); i++) {
        const AlgoStep& step = d.steps[i];
        if (step.ask != Ask::PICK_VERTEX) {
            continue;
        }
        int best = step.value[step.answers[0]];
        for (int v = 0; v < step.value.size(); v++) {
            if (v != step.answers[0] && step.vertexMark[v] == Mark::FRONTIER && step.value[v] == best) {
                clear = false;
            }
        }
    }
    t.check(clear, "2.1: no tie at any Dijkstra decision");

    const Level& toll = manager.level(3);
    AlgoResult bf = GraphAlgorithms::bellmanFord(toll.graph, toll.source);
    t.check(bf.flag && !GraphAlgorithms::dijkstra(toll.graph, toll.source).ok, "2.2: negative cycle found; Dijkstra refuses the map");

    const Level& tunnel = manager.level(4);
    AlgoResult k = GraphAlgorithms::kruskal(tunnel.graph);
    AlgoResult kp = GraphAlgorithms::prim(tunnel.graph, 0);
    t.check(k.total == 39 && kp.total == 39 && Validator::spanningTree(tunnel.graph, k.edges, k.total, reason),
            "3.1: Kruskal and Prim both give 39 and validate");

    const Level& power = manager.level(5);
    AlgoResult p = GraphAlgorithms::prim(power.graph, power.source);
    bool distinct = true;
    for (int a = 0; a < power.graph.edgeCount(); a++) {
        for (int b = a + 1; b < power.graph.edgeCount(); b++) {
            if (power.graph.edge(a).weight == power.graph.edge(b).weight) {
                distinct = false;
            }
        }
    }
    t.check(p.total == 28 && GraphAlgorithms::kruskal(power.graph).total == 28, "3.2: Prim and Kruskal both give 28");
    t.check(distinct, "3.2: all costs differ, so every Prim choice is clear");

    const Level& plan = manager.level(6);
    DynArray<int> none;
    AlgoResult topo = GraphAlgorithms::kahn(plan.graph, none);
    Graph twisted = plan.graph;
    twisted.addEdge(plan.extraFrom, plan.extraTo, 1, 0);
    t.check(!topo.flag && Validator::topologicalOrder(plan.graph, topo.order, reason), "4.1: the jobs have a valid order");
    t.check(GraphAlgorithms::kahn(twisted, none).flag, "4.1: the extra demand creates a cycle");

    const Level& crew = manager.level(7);
    AlgoResult split = GraphAlgorithms::bipartite(crew.graph);
    int groupAsks = 0;
    for (int i = 0; i < split.steps.size(); i++) {
        if (split.steps[i].ask == Ask::GROUP) {
            groupAsks++;
        }
    }
    t.check(!split.flag && groupAsks >= 4, "4.2: several van choices, then a conflict");

    const Level& weak = manager.level(8);
    AlgoResult w = GraphAlgorithms::bridges(weak.graph);
    t.check(w.edges.size() == 3 && w.vertices.size() == 3 && Validator::weakPoints(weak.graph, w.edges, w.vertices, reason),
            "5.1: 3 bridges and 3 weak districts, confirmed by removal");

    const Level& flow = manager.level(9);
    AlgoResult f = GraphAlgorithms::edmondsKarp(flow.graph, flow.source, flow.target);
    t.check(f.total == 15 && f.cutCapacity == 15 && Validator::maxFlow(flow.graph, flow.source, flow.target, f.flow, f.total, f.vertices, reason),
            "5.2: max flow 15 = min cut 15 and validates");

    LevelManager broken;
    t.check(!broken.loadText("{ \"act\": \"x\", \"levels\": [ { \"id\": \"9.9\", \"title\": \"t\", \"kind\": \"dijkstra\", "
                             "\"districts\": [ { \"label\": \"A\", \"x\": 1, \"y\": 1 } ] } ] }", error),
            "a level without a source is refused: " + error);
}

void testRandom(Tester& t) {
    t.begin("Randomized cross-checks (100 graphs)");
    string reason;
    Rng rng(2026);
    bool pathsAgree = true;
    bool treesAgree = true;
    bool weakValid = true;
    bool flowValid = true;
    bool ordersValid = true;
    for (int round = 0; round < 100; round++) {
        int n = rng.range(2, 12);
        Graph g;
        Graph d;
        d.setDirected(true);
        for (int i = 0; i < n; i++) {
            g.addVertex(to_string(i), to_string(i), 0, 0);
            d.addVertex(to_string(i), to_string(i), 0, 0);
        }
        int tries = rng.range(n, 3 * n);
        for (int i = 0; i < tries; i++) {
            int a = rng.range(0, n - 1);
            int b = rng.range(0, n - 1);
            if (a != b && g.findEdge(a, b) == -1) {
                g.addEdge(a, b, rng.range(0, 20), 0);
            }
            // Only edges from a lower to a higher id, so d is always a DAG.
            int low = a;
            int high = b;
            if (low > high) {
                low = b;
                high = a;
            }
            if (low != high && d.findEdge(low, high) == -1) {
                d.addEdge(low, high, rng.range(0, 20), rng.range(1, 15));
            }
        }
        AlgoResult dj = GraphAlgorithms::dijkstra(g, 0, false);
        AlgoResult bf = GraphAlgorithms::bellmanFord(g, 0, false);
        for (int v = 0; v < n; v++) {
            if (dj.dist[v] != bf.dist[v]) {
                pathsAgree = false;
            }
        }
        if (!Validator::shortestPaths(g, 0, dj, reason)) {
            pathsAgree = false;
        }
        AlgoResult k = GraphAlgorithms::kruskal(g, false);
        AlgoResult p = GraphAlgorithms::prim(g, 0, false);
        if (k.total != p.total || k.edges.size() != p.edges.size()) {
            treesAgree = false;
        }
        if (k.flag && !Validator::spanningTree(g, k.edges, k.total, reason)) {
            treesAgree = false;
        }
        AlgoResult w = GraphAlgorithms::bridges(g, false);
        if (!Validator::weakPoints(g, w.edges, w.vertices, reason)) {
            weakValid = false;
        }
        AlgoResult f = GraphAlgorithms::edmondsKarp(d, 0, n - 1, false);
        if (!f.flag || !Validator::maxFlow(d, 0, n - 1, f.flow, f.total, f.vertices, reason)) {
            flowValid = false;
        }
        DynArray<int> none;
        AlgoResult topo = GraphAlgorithms::kahn(d, none, false);
        if (topo.flag || !Validator::topologicalOrder(d, topo.order, reason)) {
            ordersValid = false;
        }
    }
    t.check(pathsAgree, "Dijkstra = Bellman-Ford on non-negative graphs, and validates");
    t.check(treesAgree, "Kruskal and Prim agree on weight and size");
    t.check(weakValid, "bridges and weak points match the removal check");
    t.check(flowValid, "every max flow equals its min cut and validates");
    t.check(ordersValid, "every random DAG gets a valid topological order");
}

int main(int argc, char** argv) {
    string folder = "levels";
    if (argc > 1) {
        folder = argv[1];
    }
    Tester t;
    testContainers(t);
    testGraph(t);
    testTraversal(t);
    testComponentsAndCycles(t);
    testDijkstra(t);
    testBellmanFord(t);
    testSpanningTrees(t);
    testTopological(t);
    testBipartite(t);
    testBridges(t);
    testMaxFlow(t);
    testScore(t);
    testLevels(t, folder);
    testRandom(t);
    cout << "\n" << t.passed << " passed, " << t.failed << " failed\n";
    if (t.failed > 0) {
        return 1;
    }
    return 0;
}
