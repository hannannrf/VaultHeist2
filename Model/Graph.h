#pragma once
#include <string>
#include "DynArray.h"

// One district on the city map. x and y are fixed map coordinates (800 x 560 canvas).
struct Vertex {
    int id;
    std::string label;   // short tag drawn on the map, for example "VLT"
    std::string name;    // full name, for example "Vault"
    int x;
    int y;
};

// One street. In an undirected graph 'from' and 'to' are just the two ends.
// weight = travel cost (may be negative only for Bellman-Ford), capacity = max flow.
struct Edge {
    int id;
    int from;
    int to;
    int weight;
    int capacity;
    bool directed;
};

// One adjacency-list entry: the neighbour and the street that leads to it.
struct Link {
    int to;
    int edge;
};

// Graph: vertices, edges (the edge list) and an adjacency list.
// Ids are stable: vertex i is vertices[i], edge i is edges[i].
// An undirected street is stored once in the edge list but appears in both adjacency lists.
class Graph {
public:
    Graph();

    void clear();
    void setDirected(bool value);   // call before adding edges

    int addVertex(const std::string& label, const std::string& name, int x, int y);
    // Returns the new edge id, or -1 if an end does not exist or both ends are the same.
    int addEdge(int from, int to, int weight, int capacity);

    int vertexCount() const;
    int edgeCount() const;
    bool isDirected() const;
    const Vertex& vertex(int id) const;
    const Edge& edge(int id) const;
    const DynArray<Link>& links(int id) const;

    int degree(int id) const;       // number of streets at a district (out-degree if directed)
    int inDegree(int id) const;
    int findEdge(int from, int to) const;   // -1 if there is no street from 'from' to 'to'
    int otherEnd(int edgeId, int end) const;
    int findVertex(const std::string& label) const;   // -1 if not found
    bool hasNegativeWeight() const;

    // Adjacency matrix: matrix[u][v] = id of the street from u to v, or -1.
    DynArray<DynArray<int>> matrix() const;

private:
    bool directed;
    DynArray<Vertex> vertices;
    DynArray<Edge> edges;
    DynArray<DynArray<Link>> adjacency;

    void addLink(int from, int to, int edgeId);
};
