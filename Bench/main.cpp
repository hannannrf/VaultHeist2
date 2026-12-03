// Bench: times every algorithm on random graphs of growing size (record = false, so no
// step snapshots are built) and prints each campaign level's reference result as
// execution evidence.  Usage: EscapeNetworkBench [levels folder]
#include <iostream>
#include <string>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>
#include "../Model/DynArray.h"
#include "../Model/Graph.h"
#include "../Model/GraphAlgorithms.h"
#include "../Model/LevelManager.h"
#include "../Model/Rng.h"

using namespace std;

class Bench {
public:
    static const int ALGORITHMS = 10;

    // Connected graph: a chain through all vertices plus random extra streets (about 4 per vertex).
    // dag = true makes every street go from a lower to a higher id (for Kahn and max flow).
    static Graph randomGraph(int n, bool directed, bool dag, unsigned int seed) {
        Rng rng(seed);
        Graph g;
        g.setDirected(directed);
        for (int i = 0; i < n; i++) {
            g.addVertex("V" + to_string(i), "V" + to_string(i), 0, 0);
        }
        for (int i = 1; i < n; i++) {
            g.addEdge(i - 1, i, rng.range(1, 50), rng.range(1, 30));
        }
        int extra = n * 3;
        for (int k = 0; k < extra; k++) {
            int a = rng.range(0, n - 1);
            int b = rng.range(0, n - 1);
            if (dag && a > b) {
                int t = a;
                a = b;
                b = t;
            }
            if (a != b && g.findEdge(a, b) == -1 && g.findEdge(b, a) == -1) {
                g.addEdge(a, b, rng.range(1, 50), rng.range(1, 30));
            }
        }
        return g;
    }

    static const char* name(int algo) {
        const char* names[] = { "BFS", "DFS", "Dijkstra (heap)", "Bellman-Ford", "Kruskal + Union-Find", "Prim (heap)",
                                "Kahn topological sort", "Bipartite (BFS colouring)", "Bridges / articulation", "Edmonds-Karp" };
        return names[algo];
    }

    static void run(int algo, const Graph& undirected, const Graph& dag) {
        int n = undirected.vertexCount();
        if (algo == 0) GraphAlgorithms::bfs(undirected, 0, false);
        if (algo == 1) GraphAlgorithms::dfs(undirected, 0, false);
        if (algo == 2) GraphAlgorithms::dijkstra(undirected, 0, false);
        if (algo == 3) GraphAlgorithms::bellmanFord(undirected, 0, false);
        if (algo == 4) GraphAlgorithms::kruskal(undirected, false);
        if (algo == 5) GraphAlgorithms::prim(undirected, 0, false);
        if (algo == 6) GraphAlgorithms::kahn(dag, DynArray<int>(), false);
        if (algo == 7) GraphAlgorithms::bipartite(undirected, false);
        if (algo == 8) GraphAlgorithms::bridges(undirected, false);
        if (algo == 9) GraphAlgorithms::edmondsKarp(dag, 0, n - 1, false);
    }

    // Average time of one run in microseconds: repeats until at least 50 ms have passed.
    static double time(int algo, const Graph& undirected, const Graph& dag) {
        sf::Clock clock;
        int runs = 0;
        while (clock.getElapsedTime().asSeconds() < 0.05f || runs < 3) {
            run(algo, undirected, dag);
            runs++;
        }
        return (double)clock.getElapsedTime().asMicroseconds() / runs;
    }

    static void timings() {
        const int sizes[] = { 250, 500, 1000, 2000, 4000 };
        cout << "## Timings (microseconds per run, average)\n\n";
        cout << "| Algorithm |";
        for (int s = 0; s < 5; s++) {
            cout << " V=" << sizes[s] << " |";
        }
        cout << "\n|---|";
        for (int s = 0; s < 5; s++) {
            cout << "---:|";
        }
        cout << "\n";
        DynArray<Graph> plain;
        DynArray<Graph> dags;
        for (int s = 0; s < 5; s++) {
            plain.push(randomGraph(sizes[s], false, false, 1000 + s));
            dags.push(randomGraph(sizes[s], true, true, 2000 + s));
        }
        cout << "| (edges) |";
        for (int s = 0; s < 5; s++) {
            cout << " E=" << plain[s].edgeCount() << " |";
        }
        cout << "\n";
        for (int algo = 0; algo < ALGORITHMS; algo++) {
            cout << "| " << name(algo) << " |";
            for (int s = 0; s < 5; s++) {
                cout << " " << (long long)(time(algo, plain[s], dags[s]) + 0.5) << " |";
            }
            cout << "\n";
        }
        cout << "\n";
    }

    static string labels(const Graph& g, const DynArray<int>& ids) {
        string text;
        for (int i = 0; i < ids.size(); i++) {
            if (i > 0) text += " ";
            text += g.vertex(ids[i]).label;
        }
        return text;
    }

    static void evidence(const LevelManager& levels) {
        cout << "## Reference results on the campaign maps\n\n";
        for (int i = 0; i < levels.count(); i++) {
            const Level& level = levels.level(i);
            const Graph& g = level.graph;
            int source = level.source;
            if (source < 0) {
                source = 0;
            }
            cout << "- **" << level.id << " " << level.title << "**: ";
            AlgoResult r;
            if (level.kind == LevelKind::MAP) {
                cout << g.vertexCount() << " districts, " << g.edgeCount() << " streets.\n";
                continue;
            }
            if (level.kind == LevelKind::SCOUT) {
                AlgoResult b = GraphAlgorithms::bfs(g, source, false);
                AlgoResult d = GraphAlgorithms::dfs(g, source, false);
                cout << "BFS order " << labels(g, b.order) << "; DFS order " << labels(g, d.order) << "; components "
                     << GraphAlgorithms::countComponents(g, -1, -1) << ".\n";
                continue;
            }
            if (level.kind == LevelKind::DIJKSTRA) r = GraphAlgorithms::dijkstra(g, source, false);
            if (level.kind == LevelKind::BELLMAN_FORD) r = GraphAlgorithms::bellmanFord(g, source, false);
            if (level.kind == LevelKind::KRUSKAL) r = GraphAlgorithms::kruskal(g, false);
            if (level.kind == LevelKind::PRIM) r = GraphAlgorithms::prim(g, source, false);
            if (level.kind == LevelKind::TOPO) r = GraphAlgorithms::kahn(g, DynArray<int>(), false);
            if (level.kind == LevelKind::BIPARTITE) r = GraphAlgorithms::bipartite(g, false);
            if (level.kind == LevelKind::WEAK_POINTS) r = GraphAlgorithms::bridges(g, false);
            if (level.kind == LevelKind::MAX_FLOW) r = GraphAlgorithms::edmondsKarp(g, source, level.target, false);
            cout << r.message;
            if (level.kind == LevelKind::DIJKSTRA) {
                cout << " Route " << labels(g, GraphAlgorithms::pathTo(r, level.target)) << ", cost " << r.dist[level.target] << ".";
            }
            if (level.kind == LevelKind::TOPO) {
                cout << " Order " << labels(g, r.order) << ".";
            }
            cout << "\n";
        }
        cout << "\n";
    }
};

int main(int argc, char** argv) {
    string folder = "levels";
    if (argc >= 2) {
        folder = argv[1];
    }
    LevelManager levels;
    string error;
    if (levels.loadFolder(folder, error)) {
        Bench::evidence(levels);
    } else {
        cout << "Levels not loaded (" << error << "), skipping the evidence list.\n\n";
    }
    Bench::timings();
    return 0;
}
