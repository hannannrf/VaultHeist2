#include "Validator.h"
#include "Queue.h"
#include "UnionFind.h"

using namespace std;

bool Validator::traversal(const Graph& graph, int start, const AlgoResult& result, string& reason) {
    int n = graph.vertexCount();
    if (result.order.empty() || result.order[0] != start) {
        reason = "The visit order must begin at the start district.";
        return false;
    }
    DynArray<int> position;
    position.resize(n, -1);
    for (int i = 0; i < result.order.size(); i++) {
        int v = result.order[i];
        if (v < 0 || v >= n || position[v] != -1) {
            reason = "A district is visited twice or does not exist.";
            return false;
        }
        position[v] = i;
        if (v == start) {
            continue;
        }
        int p = result.parent[v];
        int e = result.parentEdge[v];
        if (p < 0 || e < 0 || position[p] == -1) {
            reason = graph.vertex(v).name + " has no earlier parent.";
            return false;
        }
        const Edge& edge = graph.edge(e);
        bool joins = (edge.from == p && edge.to == v) || (!edge.directed && edge.from == v && edge.to == p);
        if (!joins) {
            reason = "The parent street of " + graph.vertex(v).name + " does not lead there.";
            return false;
        }
    }
    // Independently count what is reachable and compare.
    DynArray<int> seen;
    seen.resize(n, 0);
    Queue<int> queue;
    queue.enqueue(start);
    seen[start] = 1;
    int reachable = 0;
    while (!queue.empty()) {
        int u = queue.dequeue();
        reachable++;
        const DynArray<Link>& links = graph.links(u);
        for (int i = 0; i < links.size(); i++) {
            if (seen[links[i].to] == 0) {
                seen[links[i].to] = 1;
                queue.enqueue(links[i].to);
            }
        }
    }
    if (reachable != result.order.size()) {
        reason = "Visited " + to_string(result.order.size()) + " districts but " + to_string(reachable) + " are reachable.";
        return false;
    }
    return true;
}

bool Validator::route(const Graph& graph, const DynArray<int>& vertices, int& cost, string& reason) {
    cost = 0;
    if (vertices.empty()) {
        reason = "The route is empty.";
        return false;
    }
    for (int i = 0; i + 1 < vertices.size(); i++) {
        int e = graph.findEdge(vertices[i], vertices[i + 1]);
        if (e == -1) {
            reason = "No street from " + graph.vertex(vertices[i]).name + " to " + graph.vertex(vertices[i + 1]).name + ".";
            return false;
        }
        cost += graph.edge(e).weight;
    }
    return true;
}

bool Validator::shortestPaths(const Graph& graph, int source, const AlgoResult& result, string& reason) {
    int n = graph.vertexCount();
    if (result.dist[source] != 0) {
        reason = "The source must have distance 0.";
        return false;
    }
    for (int v = 0; v < n; v++) {
        if (result.dist[v] == GraphAlgorithms::INF) {
            continue;
        }
        DynArray<int> path = GraphAlgorithms::pathTo(result, v);
        int cost = 0;
        if (path.empty() || path[0] != source || !route(graph, path, cost, reason)) {
            reason = "The path to " + graph.vertex(v).name + " is broken.";
            return false;
        }
        if (cost != result.dist[v]) {
            reason = "The path to " + graph.vertex(v).name + " costs " + to_string(cost) +
                     " but the distance says " + to_string(result.dist[v]) + ".";
            return false;
        }
    }
    // Optimality: no street may still offer a cheaper way.
    for (int e = 0; e < graph.edgeCount(); e++) {
        const Edge& edge = graph.edge(e);
        for (int side = 0; side < 2; side++) {
            int a = edge.from;
            int b = edge.to;
            if (side == 1) {
                if (edge.directed) {
                    break;
                }
                a = edge.to;
                b = edge.from;
            }
            if (result.dist[a] != GraphAlgorithms::INF && result.dist[a] + edge.weight < result.dist[b]) {
                reason = "Street " + graph.vertex(a).name + " - " + graph.vertex(b).name + " could still lower a cost.";
                return false;
            }
        }
    }
    return true;
}

bool Validator::spanningTree(const Graph& graph, const DynArray<int>& edges, int total, string& reason) {
    int n = graph.vertexCount();
    if (edges.size() != n - 1) {
        reason = "A spanning tree of " + to_string(n) + " districts needs " + to_string(n - 1) + " streets.";
        return false;
    }
    UnionFind sets(n);
    int sum = 0;
    for (int i = 0; i < edges.size(); i++) {
        const Edge& edge = graph.edge(edges[i]);
        if (!sets.unite(edge.from, edge.to)) {
            reason = "Street " + graph.vertex(edge.from).name + " - " + graph.vertex(edge.to).name + " closes a loop.";
            return false;
        }
        sum += edge.weight;
    }
    if (sets.setCount() != 1) {
        reason = "The streets do not connect every district.";
        return false;
    }
    if (sum != total) {
        reason = "The streets add up to " + to_string(sum) + ", not " + to_string(total) + ".";
        return false;
    }
    return true;
}

bool Validator::topologicalOrder(const Graph& graph, const DynArray<int>& order, string& reason) {
    int n = graph.vertexCount();
    if (order.size() != n) {
        reason = "The order must list all " + to_string(n) + " jobs.";
        return false;
    }
    DynArray<int> position;
    position.resize(n, -1);
    for (int i = 0; i < n; i++) {
        if (order[i] < 0 || order[i] >= n || position[order[i]] != -1) {
            reason = "A job is listed twice.";
            return false;
        }
        position[order[i]] = i;
    }
    for (int e = 0; e < graph.edgeCount(); e++) {
        const Edge& edge = graph.edge(e);
        if (position[edge.from] > position[edge.to]) {
            reason = graph.vertex(edge.from).name + " must come before " + graph.vertex(edge.to).name + ".";
            return false;
        }
    }
    return true;
}

bool Validator::twoColouring(const Graph& graph, const DynArray<int>& colour, string& reason) {
    for (int v = 0; v < graph.vertexCount(); v++) {
        if (colour[v] != 0 && colour[v] != 1) {
            reason = graph.vertex(v).name + " has no crew.";
            return false;
        }
    }
    for (int e = 0; e < graph.edgeCount(); e++) {
        const Edge& edge = graph.edge(e);
        if (colour[edge.from] == colour[edge.to]) {
            reason = graph.vertex(edge.from).name + " and " + graph.vertex(edge.to).name + " share a crew.";
            return false;
        }
    }
    return true;
}

bool Validator::weakPoints(const Graph& graph, const DynArray<int>& bridges, const DynArray<int>& points, string& reason) {
    int base = GraphAlgorithms::countComponents(graph, -1, -1);
    for (int e = 0; e < graph.edgeCount(); e++) {
        bool real = GraphAlgorithms::countComponents(graph, -1, e) > base;
        if (real != bridges.contains(e)) {
            const Edge& edge = graph.edge(e);
            reason = "Street " + graph.vertex(edge.from).name + " - " + graph.vertex(edge.to).name;
            if (real) {
                reason += " is a bridge but was not reported.";
            } else {
                reason += " was reported as a bridge but is not one.";
            }
            return false;
        }
    }
    for (int v = 0; v < graph.vertexCount(); v++) {
        bool real = GraphAlgorithms::countComponents(graph, v, -1) > base;
        if (real != points.contains(v)) {
            reason = graph.vertex(v).name;
            if (real) {
                reason += " is a weak point but was not reported.";
            } else {
                reason += " was reported as a weak point but is not one.";
            }
            return false;
        }
    }
    return true;
}

bool Validator::maxFlow(const Graph& graph, int source, int sink, const DynArray<int>& flow, int value,
                        const DynArray<int>& sourceSide, string& reason) {
    int n = graph.vertexCount();
    DynArray<int> balance;   // flow in minus flow out
    balance.resize(n, 0);
    for (int e = 0; e < graph.edgeCount(); e++) {
        const Edge& edge = graph.edge(e);
        if (flow[e] < 0 || flow[e] > edge.capacity) {
            reason = "Street " + graph.vertex(edge.from).name + " -> " + graph.vertex(edge.to).name + " breaks its capacity.";
            return false;
        }
        balance[edge.to] += flow[e];
        balance[edge.from] -= flow[e];
    }
    for (int v = 0; v < n; v++) {
        if (v != source && v != sink && balance[v] != 0) {
            reason = "Flow in and out of " + graph.vertex(v).name + " is not equal.";
            return false;
        }
    }
    if (-balance[source] != value || balance[sink] != value) {
        reason = "The flow leaving the source is not the reported value.";
        return false;
    }
    if (!sourceSide.contains(source) || sourceSide.contains(sink)) {
        reason = "The cut must separate the source from the sink.";
        return false;
    }
    int cut = 0;
    for (int e = 0; e < graph.edgeCount(); e++) {
        const Edge& edge = graph.edge(e);
        if (sourceSide.contains(edge.from) && !sourceSide.contains(edge.to)) {
            cut += edge.capacity;
        }
    }
    if (cut != value) {
        reason = "Flow " + to_string(value) + " does not equal the cut capacity " + to_string(cut) + ".";
        return false;
    }
    return true;
}

bool Validator::negativeCycle(const Graph& graph, const DynArray<int>& cycle, int& total, string& reason) {
    total = 0;
    if (cycle.size() < 2) {
        reason = "A cycle needs at least two districts.";
        return false;
    }
    for (int i = 0; i < cycle.size(); i++) {
        int from = cycle[i];
        int to = cycle[(i + 1) % cycle.size()];
        int e = graph.findEdge(from, to);
        if (e == -1) {
            reason = "There is no street from " + graph.vertex(from).name + " to " + graph.vertex(to).name + ".";
            return false;
        }
        total += graph.edge(e).weight;
    }
    if (total >= 0) {
        reason = "The loop costs " + to_string(total) + ", which is not negative.";
        return false;
    }
    return true;
}

bool Validator::bipartiteConflict(const Graph& graph, const DynArray<int>& colour, int edge, string& reason) {
    if (edge < 0 || edge >= graph.edgeCount()) {
        reason = "No conflict street was given.";
        return false;
    }
    const Edge& e = graph.edge(edge);
    if (colour[e.from] == -1 || colour[e.from] != colour[e.to]) {
        reason = "The two ends of that street are not in the same crew.";
        return false;
    }
    return true;
}
