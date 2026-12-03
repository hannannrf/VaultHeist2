#include "Graph.h"

using namespace std;

Graph::Graph() {
    directed = false;
}

void Graph::clear() {
    vertices.clear();
    edges.clear();
    adjacency.clear();
}

void Graph::setDirected(bool value) {
    directed = value;
}

int Graph::addVertex(const string& label, const string& name, int x, int y) {
    Vertex vertex;
    vertex.id = vertices.size();
    vertex.label = label;
    vertex.name = name;
    vertex.x = x;
    vertex.y = y;
    vertices.push(vertex);
    adjacency.push(DynArray<Link>());
    return vertex.id;
}

int Graph::addEdge(int from, int to, int weight, int capacity) {
    if (from < 0 || to < 0 || from >= vertices.size() || to >= vertices.size() || from == to) {
        return -1;
    }
    Edge edge;
    edge.id = edges.size();
    edge.from = from;
    edge.to = to;
    edge.weight = weight;
    edge.capacity = capacity;
    edge.directed = directed;
    edges.push(edge);
    addLink(from, to, edge.id);
    if (!directed) {
        addLink(to, from, edge.id);
    }
    return edge.id;
}

// Keeps every adjacency list sorted by neighbour id, so traversals always
// look at neighbours in the same order (the order the player is told).
void Graph::addLink(int from, int to, int edgeId) {
    Link link;
    link.to = to;
    link.edge = edgeId;
    DynArray<Link>& list = adjacency[from];
    int place = list.size();
    while (place > 0 && list[place - 1].to > to) {
        place--;
    }
    list.insertAt(place, link);
}

int Graph::vertexCount() const {
    return vertices.size();
}

int Graph::edgeCount() const {
    return edges.size();
}

bool Graph::isDirected() const {
    return directed;
}

const Vertex& Graph::vertex(int id) const {
    return vertices[id];
}

const Edge& Graph::edge(int id) const {
    return edges[id];
}

const DynArray<Link>& Graph::links(int id) const {
    return adjacency[id];
}

int Graph::degree(int id) const {
    return adjacency[id].size();
}

int Graph::inDegree(int id) const {
    if (!directed) {
        return degree(id);
    }
    int count = 0;
    for (int i = 0; i < edges.size(); i++) {
        if (edges[i].to == id) {
            count++;
        }
    }
    return count;
}

int Graph::findEdge(int from, int to) const {
    if (from < 0 || from >= vertices.size()) {
        return -1;
    }
    const DynArray<Link>& list = adjacency[from];
    for (int i = 0; i < list.size(); i++) {
        if (list[i].to == to) {
            return list[i].edge;
        }
    }
    return -1;
}

int Graph::otherEnd(int edgeId, int end) const {
    if (edges[edgeId].from == end) {
        return edges[edgeId].to;
    }
    return edges[edgeId].from;
}

int Graph::findVertex(const string& label) const {
    for (int i = 0; i < vertices.size(); i++) {
        if (vertices[i].label == label) {
            return i;
        }
    }
    return -1;
}

bool Graph::hasNegativeWeight() const {
    for (int i = 0; i < edges.size(); i++) {
        if (edges[i].weight < 0) {
            return true;
        }
    }
    return false;
}

DynArray<DynArray<int>> Graph::matrix() const {
    DynArray<DynArray<int>> grid;
    for (int row = 0; row < vertices.size(); row++) {
        DynArray<int> line;
        line.resize(vertices.size(), -1);
        grid.push(line);
    }
    for (int i = 0; i < edges.size(); i++) {
        grid[edges[i].from][edges[i].to] = i;
        if (!directed) {
            grid[edges[i].to][edges[i].from] = i;
        }
    }
    return grid;
}
