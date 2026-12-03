#pragma once
#include <string>
#include "DynArray.h"
#include "Graph.h"

// How a vertex or street is drawn in one step. Follows the PDF's visual conventions;
// the renderer always adds a word or symbol too, so colour is never the only cue.
class Mark {
public:
    static const int UNSEEN = 0;     // neutral grey
    static const int FRONTIER = 1;   // blue: waiting in the queue, stack or heap
    static const int CURRENT = 2;    // gold: being looked at right now
    static const int DONE = 3;       // teal: visited, settled or processed
    static const int ACCEPTED = 4;   // green: on the final path, tree or order
    static const int REJECTED = 5;   // red: rejected, conflict or weak point
};

// What the player must answer before the next step, if anything.
class Ask {
public:
    static const int NONE = 0;
    static const int PICK_VERTEX = 1;   // click one of 'answers' (vertex ids)
    static const int PICK_EDGE = 2;     // click one of 'answers' (edge ids)
    static const int ACCEPT_SKIP = 3;   // answers holds 1 (accept) or 0 (skip)
    static const int GROUP = 4;         // answers holds 0 (crew A) or 1 (crew B)
};

// One picture of an algorithm's state. The renderer only draws these;
// it never runs algorithm logic itself.
struct AlgoStep {
    std::string note;           // what just happened, in plain words
    int focusVertex;            // -1 if none
    int focusEdge;              // -1 if none
    DynArray<int> vertexMark;   // Mark per vertex
    DynArray<int> edgeMark;     // Mark per edge
    DynArray<int> value;        // per vertex: distance, colour, in-degree, set or discovery time
    DynArray<int> value2;       // per vertex: low-link value (bridges only)
    DynArray<int> edgeValue;    // per edge: flow (max flow only)
    std::string listName;       // "Queue", "Stack", "Min-heap", ...
    DynArray<int> list;         // vertex ids, or edge ids for edge lists
    DynArray<int> listKey;      // heap keys (same length as list), or empty
    bool listHoldsEdges;
    int ask;                    // Ask:: value
    DynArray<int> answers;      // every correct answer for this question
    std::string question;
};

// Everything an algorithm run produces. Each algorithm fills the fields it needs.
struct AlgoResult {
    bool ok;                       // false if the input breaks the algorithm's rules
    std::string message;           // short summary of the outcome
    DynArray<AlgoStep> steps;      // empty when recording is switched off
    DynArray<int> order;           // visit, settle or topological order
    DynArray<int> parent;          // per vertex, -1 for none
    DynArray<int> parentEdge;      // per vertex, -1 for none
    DynArray<int> dist;            // per vertex, GraphAlgorithms::INF if unreachable
    DynArray<int> group;           // per vertex: component id or colour
    DynArray<int> disc;            // per vertex: DFS discovery time (bridges)
    DynArray<int> low;             // per vertex: low-link value (bridges)
    DynArray<int> edges;           // MST edges, bridges, min-cut edges or cycle edges
    DynArray<int> vertices;        // articulation points, source side of the cut or cycle
    DynArray<int> flow;            // per edge (max flow)
    int total;                     // MST weight, max-flow value or component count
    int cutCapacity;               // capacity of the minimum cut (max flow)
    bool flag;                     // cycle found / negative cycle / bipartite / spanning tree exists
    int badEdge;                   // cycle-closing edge or bipartite conflict, -1 if none
};

// All algorithms are pure logic: no SFML, no drawing. Pass record = false
// to skip building steps (benchmarks).
class GraphAlgorithms {
public:
    static const int INF = 1000000000;

    static AlgoResult bfs(const Graph& graph, int start, bool record = true);
    static AlgoResult dfs(const Graph& graph, int start, bool record = true);
    static AlgoResult components(const Graph& graph, bool record = true);
    static AlgoResult undirectedCycle(const Graph& graph, bool record = true);
    static AlgoResult dijkstra(const Graph& graph, int source, bool record = true);
    static AlgoResult bellmanFord(const Graph& graph, int source, bool record = true);
    static AlgoResult kruskal(const Graph& graph, bool record = true);
    static AlgoResult prim(const Graph& graph, int start, bool record = true);
    // picks: vertices the player chose, in order. A pick that is not ready is ignored.
    static AlgoResult kahn(const Graph& graph, const DynArray<int>& picks, bool record = true);
    static AlgoResult bipartite(const Graph& graph, bool record = true);
    static AlgoResult bridges(const Graph& graph, bool record = true);
    static AlgoResult edmondsKarp(const Graph& graph, int source, int sink, bool record = true);

    // Vertices from the run's source to target using parent links; empty if unreachable.
    static DynArray<int> pathTo(const AlgoResult& result, int target);
    // Connected components (undirected view) with one vertex and/or one edge removed (-1 = none).
    static int countComponents(const Graph& graph, int skipVertex, int skipEdge);
    // Edges sorted by (weight, id) with merge sort: O(E log E).
    static DynArray<int> sortEdgesByWeight(const Graph& graph);
};
