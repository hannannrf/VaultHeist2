#pragma once
#include <string>
#include "DynArray.h"
#include "Graph.h"
#include "GraphAlgorithms.h"

// Validator checks results against correctness invariants, independently of the
// algorithm that produced them and of the GUI. Each check returns true if the
// result is correct; otherwise 'reason' says what is wrong.
class Validator {
public:
    // Every reachable vertex visited exactly once, parent links are real streets.
    static bool traversal(const Graph& graph, int start, const AlgoResult& result, std::string& reason);
    // Route follows real streets from first to last vertex; 'cost' gets its total weight.
    static bool route(const Graph& graph, const DynArray<int>& vertices, int& cost, std::string& reason);
    // Every reported path adds up to its distance, and no street can still lower a distance.
    static bool shortestPaths(const Graph& graph, int source, const AlgoResult& result, std::string& reason);
    // V-1 streets, connected and without loops, with the reported total weight.
    static bool spanningTree(const Graph& graph, const DynArray<int>& edges, int total, std::string& reason);
    // Every vertex once and every directed street goes forward in the order.
    static bool topologicalOrder(const Graph& graph, const DynArray<int>& order, std::string& reason);
    // Every vertex has crew 0 or 1 and no street joins two of the same crew.
    static bool twoColouring(const Graph& graph, const DynArray<int>& colour, std::string& reason);
    // Removing each reported bridge / weak point raises the component count, and nothing else does.
    static bool weakPoints(const Graph& graph, const DynArray<int>& bridges, const DynArray<int>& points, std::string& reason);
    // Capacity limits and flow conservation hold, and flow value = capacity of the cut.
    static bool maxFlow(const Graph& graph, int source, int sink, const DynArray<int>& flow, int value,
                        const DynArray<int>& sourceSide, std::string& reason);
    // Each district in 'cycle' has a street to the next (wrapping round) and the loop costs less than 0.
    static bool negativeCycle(const Graph& graph, const DynArray<int>& cycle, int& total, std::string& reason);
    // Both ends of 'edge' are in the same crew, so no two-colouring can exist.
    static bool bipartiteConflict(const Graph& graph, const DynArray<int>& colour, int edge, std::string& reason);
};
