#pragma once
#include <string>
#include "DynArray.h"
#include "Graph.h"

// Which algorithm a mission is built around.
class LevelKind {
public:
    static const int MAP = 0;            // 1.1 representations
    static const int SCOUT = 1;          // 1.2 BFS, DFS, components, cycle
    static const int DIJKSTRA = 2;       // 2.1
    static const int BELLMAN_FORD = 3;   // 2.2
    static const int KRUSKAL = 4;        // 3.1
    static const int PRIM = 5;           // 3.2
    static const int TOPO = 6;           // 4.1 Kahn
    static const int BIPARTITE = 7;      // 4.2
    static const int WEAK_POINTS = 8;    // 5.1 bridges and articulation points
    static const int MAX_FLOW = 9;       // 5.2 Edmonds-Karp

    // -1 if the name is unknown.
    static int fromName(const std::string& name) {
        const char* names[] = { "map", "scout", "dijkstra", "bellmanford", "kruskal",
                                "prim", "topo", "bipartite", "weakpoints", "maxflow" };
        for (int i = 0; i < 10; i++) {
            if (name == names[i]) {
                return i;
            }
        }
        return -1;
    }
};

// A quiz question (used by level 1.1 and as a first check in some levels).
class QuestionKind {
public:
    static const int NEIGHBOURS = 0;     // click every neighbour of 'vertex', then submit
    static const int MOST_STREETS = 1;   // click a district with the highest degree
    static const int CHOICE = 2;         // pick one of 'options'
};

struct Question {
    int kind;
    std::string text;
    int vertex;                          // NEIGHBOURS only
    DynArray<std::string> options;       // CHOICE only
    int answer;                          // CHOICE only: index into options
};

// One mission, loaded from levels/actN.json. Reference answers are never stored
// here; the game always computes them with GraphAlgorithms.
struct Level {
    std::string id;          // "2.1"
    std::string act;         // "Act 2: The Getaway"
    std::string title;
    std::string mission;     // the goal in one or two sentences
    std::string topic;       // the data-structure idea behind it
    std::string briefing;    // how to play this mission
    int kind;
    Graph graph;
    int source;              // -1 if not used
    int target;              // -1 if not used
    int penalty;             // heat added by a wrong choice
    int mistakesAllowed;     // budget on non-route levels
    DynArray<Question> questions;
    int extraFrom;           // 4.1: street added for the "is an order still possible?" check
    int extraTo;
};
