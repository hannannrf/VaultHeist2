#include "GraphAlgorithms.h"
#include "MinHeap.h"
#include "Queue.h"
#include "Stack.h"
#include "UnionFind.h"

using namespace std;

// Recorder keeps the current marks and values of one run and copies them
// into a new AlgoStep each time something meaningful happens.
class Recorder {
public:
    bool on;
    AlgoResult& result;
    const Graph& graph;
    DynArray<int> vertexMark;
    DynArray<int> edgeMark;
    DynArray<int> value;
    DynArray<int> value2;
    DynArray<int> edgeValue;
    string listName;
    DynArray<int> list;
    DynArray<int> listKey;
    bool listHoldsEdges;

    Recorder(const Graph& g, AlgoResult& output, bool record) : result(output), graph(g) {
        on = record;
        int n = g.vertexCount();
        vertexMark.resize(n, Mark::UNSEEN);
        edgeMark.resize(g.edgeCount(), Mark::UNSEEN);
        value.resize(n, 0);
        value2.resize(n, 0);
        edgeValue.resize(g.edgeCount(), 0);
        listHoldsEdges = false;

        output.ok = true;
        output.total = 0;
        output.cutCapacity = 0;
        output.flag = false;
        output.badEdge = -1;
        output.parent.resize(n, -1);
        output.parentEdge.resize(n, -1);
        output.dist.resize(n, GraphAlgorithms::INF);
        output.group.resize(n, -1);
    }

    void add(const string& note, int vertex, int edge) {
        push(note, vertex, edge, Ask::NONE, DynArray<int>(), "");
    }

    // A step where the player has to answer before the run goes on.
    void ask(const string& question, int kind, const DynArray<int>& answers) {
        push(question, -1, -1, kind, answers, question);
    }

    // Snapshot copies are display only, so they are skipped when not recording
    // (otherwise each step would cost O(V) and the whole run O(V^2)).
    void setHeap(const MinHeap& heap) {
        if (!on) {
            return;
        }
        list.clear();
        listKey.clear();
        for (int i = 0; i < heap.size(); i++) {
            list.push(heap.valueAt(i));
            listKey.push(heap.keyAt(i));
        }
    }

    string name(int vertex) const {
        return graph.vertex(vertex).name;
    }

    string street(int edge) const {
        const Edge& e = graph.edge(edge);
        string arrow = " - ";
        if (e.directed) {
            arrow = " -> ";
        }
        return graph.vertex(e.from).name + arrow + graph.vertex(e.to).name;
    }

    static DynArray<int> one(int item) {
        DynArray<int> items;
        items.push(item);
        return items;
    }

    static string number(int value) {
        if (value >= GraphAlgorithms::INF) {
            return "inf";
        }
        return to_string(value);
    }

private:
    void push(const string& note, int vertex, int edge, int kind, const DynArray<int>& answers, const string& question) {
        if (!on) {
            return;
        }
        AlgoStep step;
        step.note = note;
        step.focusVertex = vertex;
        step.focusEdge = edge;
        step.vertexMark = vertexMark;
        step.edgeMark = edgeMark;
        step.value = value;
        step.value2 = value2;
        step.edgeValue = edgeValue;
        step.listName = listName;
        step.list = list;
        step.listKey = listKey;
        step.listHoldsEdges = listHoldsEdges;
        step.ask = kind;
        step.answers = answers;
        step.question = question;
        result.steps.push(step);
    }
};

// ---------------------------------------------------------------- BFS

AlgoResult GraphAlgorithms::bfs(const Graph& graph, int start, bool record) {
    AlgoResult result;
    Recorder rec(graph, result, record);
    rec.value.resize(0, 0);
    rec.value.resize(graph.vertexCount(), INF);
    rec.listName = "Queue";

    Queue<int> queue;
    result.dist[start] = 0;
    rec.value[start] = 0;
    queue.enqueue(start);
    rec.vertexMark[start] = Mark::FRONTIER;
    if (rec.on) {
        rec.list = queue.items();
    }
    rec.add("Start at " + rec.name(start) + ". It goes into the queue.", start, -1);

    while (!queue.empty()) {
        rec.ask("Which district leaves the queue next?", Ask::PICK_VERTEX, Recorder::one(queue.peek()));
        int u = queue.dequeue();
        result.order.push(u);
        rec.vertexMark[u] = Mark::CURRENT;
        if (rec.on) {
            rec.list = queue.items();
        }
        rec.add(rec.name(u) + " leaves the front of the queue. Check its streets.", u, -1);

        const DynArray<Link>& links = graph.links(u);
        for (int i = 0; i < links.size(); i++) {
            int v = links[i].to;
            int e = links[i].edge;
            if (result.dist[v] == INF) {
                result.dist[v] = result.dist[u] + 1;
                result.parent[v] = u;
                result.parentEdge[v] = e;
                queue.enqueue(v);
                rec.value[v] = result.dist[v];
                rec.vertexMark[v] = Mark::FRONTIER;
                rec.edgeMark[e] = Mark::ACCEPTED;
                if (rec.on) {
                    rec.list = queue.items();
                }
                rec.add("Found " + rec.name(v) + ", " + to_string(result.dist[v]) +
                        " streets from the start. It joins the back of the queue.", v, e);
            }
        }
        rec.vertexMark[u] = Mark::DONE;
    }

    result.total = result.order.size();
    result.message = "Queue is empty. " + to_string(result.total) + " districts reached, closest first.";
    rec.add(result.message, -1, -1);
    return result;
}

// ---------------------------------------------------------------- DFS

AlgoResult GraphAlgorithms::dfs(const Graph& graph, int start, bool record) {
    AlgoResult result;
    Recorder rec(graph, result, record);
    rec.listName = "Stack";

    DynArray<int> seen;
    seen.resize(graph.vertexCount(), 0);
    Stack<int> stack;   // districts waiting to be visited
    Stack<int> via;     // the street used to reach each of them (same order)
    stack.push(start);
    via.push(-1);
    rec.vertexMark[start] = Mark::FRONTIER;
    if (rec.on) {
        rec.list = stack.items();
    }
    rec.add("Start at " + rec.name(start) + ". It goes on the stack.", start, -1);

    while (!stack.empty()) {
        int top = stack.peek();
        if (seen[top] == 1) {
            stack.pop();
            via.pop();
            if (rec.on) {
                rec.list = stack.items();
            }
            rec.add(rec.name(top) + " was already visited, so it is dropped from the stack.", top, -1);
            continue;
        }
        rec.ask("Which district comes off the top of the stack?", Ask::PICK_VERTEX, Recorder::one(top));
        int u = stack.pop();
        int e = via.pop();
        seen[u] = 1;
        result.order.push(u);
        if (e != -1) {
            result.parent[u] = graph.otherEnd(e, u);
            result.parentEdge[u] = e;
            rec.edgeMark[e] = Mark::ACCEPTED;
        }
        rec.vertexMark[u] = Mark::CURRENT;
        rec.value[u] = result.order.size();

        // Push in reverse so the lowest neighbour ends up on top and is visited first.
        const DynArray<Link>& links = graph.links(u);
        for (int i = links.size() - 1; i >= 0; i--) {
            int v = links[i].to;
            if (seen[v] == 0) {
                stack.push(v);
                via.push(links[i].edge);
                rec.vertexMark[v] = Mark::FRONTIER;
            }
        }
        if (rec.on) {
            rec.list = stack.items();
        }
        rec.add("Visit " + rec.name(u) + " (number " + to_string(result.order.size()) +
                "). Its unvisited neighbours go on the stack.", u, e);
        rec.vertexMark[u] = Mark::DONE;
    }

    result.total = result.order.size();
    result.message = "Stack is empty. " + to_string(result.total) + " districts reached, deepest first.";
    rec.add(result.message, -1, -1);
    return result;
}

// ---------------------------------------------------------------- components

AlgoResult GraphAlgorithms::components(const Graph& graph, bool record) {
    AlgoResult result;
    Recorder rec(graph, result, record);
    if (graph.isDirected()) {
        result.ok = false;
        result.message = "Connected components are defined here for undirected graphs.";
        return result;
    }
    rec.value.resize(0, 0);
    rec.value.resize(graph.vertexCount(), -1);

    int count = 0;
    for (int s = 0; s < graph.vertexCount(); s++) {
        if (result.group[s] != -1) {
            continue;
        }
        // Breadth-first search labels everything reachable from s with the same area number.
        Queue<int> queue;
        queue.enqueue(s);
        result.group[s] = count;
        string members;
        while (!queue.empty()) {
            int u = queue.dequeue();
            rec.vertexMark[u] = Mark::DONE;
            rec.value[u] = count;
            if (!members.empty()) {
                members += ", ";
            }
            members += rec.name(u);
            const DynArray<Link>& links = graph.links(u);
            for (int i = 0; i < links.size(); i++) {
                int v = links[i].to;
                if (result.group[v] == -1) {
                    result.group[v] = count;
                    queue.enqueue(v);
                }
            }
        }
        count++;
        rec.add("Area " + to_string(count) + ": " + members + ".", s, -1);
    }

    result.total = count;
    result.flag = (count == 1);
    result.message = to_string(count) + " separate areas.";
    return result;
}

// ---------------------------------------------------------------- cycle detection

AlgoResult GraphAlgorithms::undirectedCycle(const Graph& graph, bool record) {
    AlgoResult result;
    Recorder rec(graph, result, record);
    if (graph.isDirected()) {
        result.ok = false;
        result.message = "This cycle check is for undirected graphs.";
        return result;
    }

    int n = graph.vertexCount();
    DynArray<int> seen;
    seen.resize(n, 0);
    int closingEdge = -1;
    int closingFrom = -1;

    for (int s = 0; s < n && closingEdge == -1; s++) {
        if (seen[s] == 1) {
            continue;
        }
        Stack<int> stack;
        Stack<int> via;
        stack.push(s);
        via.push(-1);
        while (!stack.empty() && closingEdge == -1) {
            int u = stack.pop();
            int e = via.pop();
            if (seen[u] == 1) {
                continue;
            }
            seen[u] = 1;
            if (e != -1) {
                result.parent[u] = graph.otherEnd(e, u);
                result.parentEdge[u] = e;
                rec.edgeMark[e] = Mark::DONE;
            }
            rec.vertexMark[u] = Mark::DONE;
            rec.add("Visit " + rec.name(u) + ".", u, e);

            const DynArray<Link>& links = graph.links(u);
            for (int i = links.size() - 1; i >= 0; i--) {
                int v = links[i].to;
                if (seen[v] == 0) {
                    stack.push(v);
                    via.push(links[i].edge);
                } else if (links[i].edge != result.parentEdge[u]) {
                    // A visited district reached by a street that is not the one we came in on:
                    // the two are already joined another way, so this street closes a loop.
                    closingEdge = links[i].edge;
                    closingFrom = u;
                }
            }
        }
    }

    if (closingEdge == -1) {
        result.message = "No loop: every area is a tree.";
        rec.add(result.message, -1, -1);
        return result;
    }

    // Mark the loop: walk both ends up the search tree until the paths meet.
    result.flag = true;
    result.badEdge = closingEdge;
    int other = graph.otherEnd(closingEdge, closingFrom);
    DynArray<int> onPath;
    onPath.resize(n, 0);
    int walk = closingFrom;
    while (walk != -1) {
        onPath[walk] = 1;
        walk = result.parent[walk];
    }
    int meet = other;
    while (onPath[meet] == 0) {
        result.vertices.push(meet);
        result.edges.push(result.parentEdge[meet]);
        meet = result.parent[meet];
    }
    walk = closingFrom;
    while (walk != meet) {
        result.vertices.push(walk);
        result.edges.push(result.parentEdge[walk]);
        walk = result.parent[walk];
    }
    result.vertices.push(meet);
    result.edges.push(closingEdge);
    for (int i = 0; i < result.vertices.size(); i++) {
        rec.vertexMark[result.vertices[i]] = Mark::REJECTED;
    }
    for (int i = 0; i < result.edges.size(); i++) {
        rec.edgeMark[result.edges[i]] = Mark::REJECTED;
    }
    result.message = "Street " + rec.street(closingEdge) + " closes a loop of " +
                     to_string(result.edges.size()) + " streets.";
    rec.add(result.message, closingFrom, closingEdge);
    return result;
}

// ---------------------------------------------------------------- Dijkstra

AlgoResult GraphAlgorithms::dijkstra(const Graph& graph, int source, bool record) {
    AlgoResult result;
    Recorder rec(graph, result, record);
    if (graph.hasNegativeWeight()) {
        result.ok = false;
        result.message = "Dijkstra needs non-negative travel costs. Use Bellman-Ford for negative streets.";
        return result;
    }
    int n = graph.vertexCount();
    rec.value.resize(0, 0);
    rec.value.resize(n, INF);
    rec.listName = "Min-heap (cost, district)";

    DynArray<int> settled;
    settled.resize(n, 0);
    MinHeap heap;
    result.dist[source] = 0;
    rec.value[source] = 0;
    heap.push(0, source);
    rec.vertexMark[source] = Mark::FRONTIER;
    rec.setHeap(heap);
    rec.add("Start at " + rec.name(source) + " with cost 0. Every other cost is unknown (inf).", source, -1);

    while (!heap.empty()) {
        int top = heap.topValue();
        if (settled[top] == 1) {
            int key;
            int item;
            heap.pop(key, item);
            rec.setHeap(heap);
            rec.add("Old heap entry (" + to_string(key) + ", " + rec.name(item) +
                    ") is out of date. Throw it away.", item, -1);
            continue;
        }
        rec.ask("Which unsettled district has the smallest cost so far?", Ask::PICK_VERTEX, Recorder::one(top));
        int key;
        int u;
        heap.pop(key, u);
        settled[u] = 1;
        result.order.push(u);
        rec.vertexMark[u] = Mark::CURRENT;
        if (result.parentEdge[u] != -1) {
            rec.edgeMark[result.parentEdge[u]] = Mark::DONE;
        }
        rec.setHeap(heap);
        rec.add(rec.name(u) + " is settled at cost " + to_string(result.dist[u]) +
                ". No cheaper way can exist.", u, result.parentEdge[u]);

        const DynArray<Link>& links = graph.links(u);
        for (int i = 0; i < links.size(); i++) {
            int v = links[i].to;
            int e = links[i].edge;
            if (settled[v] == 1) {
                continue;
            }
            int weight = graph.edge(e).weight;
            int candidate = result.dist[u] + weight;
            int before = rec.edgeMark[e];
            rec.edgeMark[e] = Mark::CURRENT;
            string sum = to_string(result.dist[u]) + " + " + to_string(weight) + " = " + to_string(candidate);
            if (candidate < result.dist[v]) {
                string old = Recorder::number(result.dist[v]);
                if (result.parentEdge[v] != -1) {
                    rec.edgeMark[result.parentEdge[v]] = Mark::UNSEEN;
                }
                result.dist[v] = candidate;
                result.parent[v] = u;
                result.parentEdge[v] = e;
                heap.push(candidate, v);
                rec.value[v] = candidate;
                rec.vertexMark[v] = Mark::FRONTIER;
                rec.setHeap(heap);
                rec.add("Relax " + rec.street(e) + ": " + sum + ", better than " + old + ".", v, e);
                rec.edgeMark[e] = Mark::FRONTIER;
            } else {
                rec.add("Check " + rec.street(e) + ": " + sum + ", not better than " +
                        to_string(result.dist[v]) + ".", v, e);
                rec.edgeMark[e] = before;
            }
        }
        rec.vertexMark[u] = Mark::DONE;
    }

    result.message = "Every reachable district is settled with its cheapest cost.";
    rec.add(result.message, -1, -1);
    return result;
}

// ---------------------------------------------------------------- Bellman-Ford

AlgoResult GraphAlgorithms::bellmanFord(const Graph& graph, int source, bool record) {
    AlgoResult result;
    Recorder rec(graph, result, record);
    int n = graph.vertexCount();
    int m = graph.edgeCount();
    rec.value.resize(0, 0);
    rec.value.resize(n, INF);
    result.dist[source] = 0;
    rec.value[source] = 0;
    rec.vertexMark[source] = Mark::DONE;
    rec.add("Start at " + rec.name(source) + " with cost 0. Check every street, up to " +
            to_string(n - 1) + " passes.", source, -1);

    for (int pass = 1; pass < n; pass++) {
        int changes = 0;
        for (int e = 0; e < m; e++) {
            const Edge& edge = graph.edge(e);
            // An undirected street can be used both ways, so try both directions.
            int tries = 1;
            if (!edge.directed) {
                tries = 2;
            }
            for (int t = 0; t < tries; t++) {
                int a = edge.from;
                int b = edge.to;
                if (t == 1) {
                    a = edge.to;
                    b = edge.from;
                }
                if (result.dist[a] == INF || result.dist[a] + edge.weight >= result.dist[b]) {
                    continue;
                }
                string old = Recorder::number(result.dist[b]);
                result.dist[b] = result.dist[a] + edge.weight;
                result.parent[b] = a;
                result.parentEdge[b] = e;
                changes++;
                rec.value[b] = result.dist[b];
                rec.vertexMark[b] = Mark::DONE;
                for (int k = 0; k < m; k++) {
                    rec.edgeMark[k] = Mark::UNSEEN;
                }
                for (int k = 0; k < n; k++) {
                    if (result.parentEdge[k] != -1) {
                        rec.edgeMark[result.parentEdge[k]] = Mark::DONE;
                    }
                }
                rec.edgeMark[e] = Mark::CURRENT;
                rec.add("Pass " + to_string(pass) + ": relax " + rec.street(e) + ": " +
                        to_string(result.dist[a]) + " + (" + to_string(edge.weight) + ") = " +
                        to_string(result.dist[b]) + ", better than " + old + ".", b, e);
            }
        }
        if (changes == 0) {
            rec.add("Pass " + to_string(pass) + " changed nothing, so every cost is final. Stop early.", -1, -1);
            break;
        }
        rec.add("Pass " + to_string(pass) + " done: " + to_string(changes) + " costs lowered.", -1, -1);
    }

    // One more pass: any street that can still lower a cost proves a negative cycle.
    int evidenceVertex = -1;
    for (int e = 0; e < m; e++) {
        const Edge& edge = graph.edge(e);
        int tries = 1;
        if (!edge.directed) {
            tries = 2;
        }
        for (int t = 0; t < tries; t++) {
            int a = edge.from;
            int b = edge.to;
            if (t == 1) {
                a = edge.to;
                b = edge.from;
            }
            if (result.dist[a] != INF && result.dist[a] + edge.weight < result.dist[b]) {
                if (!result.edges.contains(e)) {
                    result.edges.push(e);
                }
                if (evidenceVertex == -1) {
                    evidenceVertex = b;
                    // Apply this one relaxation so the parent links lead into the cycle.
                    result.dist[b] = result.dist[a] + edge.weight;
                    result.parent[b] = a;
                    result.parentEdge[b] = e;
                }
            }
        }
    }

    if (evidenceVertex == -1) {
        result.message = "No negative cycle can be reached. Cheapest costs from " + rec.name(source) + " are final.";
        rec.add(result.message, -1, -1);
        return result;
    }

    rec.ask("One more pass: which street can still lower a cost?", Ask::PICK_EDGE, result.edges);
    result.flag = true;
    // After n parent steps we are sure to be standing on the cycle itself.
    int onCycle = evidenceVertex;
    for (int i = 0; i < n; i++) {
        onCycle = result.parent[onCycle];
    }
    int walk = onCycle;
    do {
        result.vertices.push(walk);
        rec.vertexMark[walk] = Mark::REJECTED;
        rec.edgeMark[result.parentEdge[walk]] = Mark::REJECTED;
        walk = result.parent[walk];
    } while (walk != onCycle && result.vertices.size() <= n);
    result.vertices.reverse();
    result.message = "Toll trap! A negative cycle is reachable from " + rec.name(source) +
                     ", so no cheapest route exists.";
    rec.add(result.message, onCycle, -1);
    return result;
}

// ---------------------------------------------------------------- Kruskal

// Merge sort helper for sorting edge ids by (weight, id).
class EdgeSorter {
public:
    static bool before(const Graph& graph, int a, int b) {
        if (graph.edge(a).weight != graph.edge(b).weight) {
            return graph.edge(a).weight < graph.edge(b).weight;
        }
        return a < b;
    }

    static void sort(const Graph& graph, DynArray<int>& ids, DynArray<int>& temp, int left, int right) {
        if (right - left < 1) {
            return;
        }
        int middle = (left + right) / 2;
        sort(graph, ids, temp, left, middle);
        sort(graph, ids, temp, middle + 1, right);
        int i = left;
        int j = middle + 1;
        int k = left;
        while (i <= middle && j <= right) {
            if (before(graph, ids[j], ids[i])) {
                temp[k] = ids[j];
                j++;
            } else {
                temp[k] = ids[i];
                i++;
            }
            k++;
        }
        while (i <= middle) {
            temp[k] = ids[i];
            i++;
            k++;
        }
        while (j <= right) {
            temp[k] = ids[j];
            j++;
            k++;
        }
        for (int p = left; p <= right; p++) {
            ids[p] = temp[p];
        }
    }
};

DynArray<int> GraphAlgorithms::sortEdgesByWeight(const Graph& graph) {
    DynArray<int> ids;
    for (int i = 0; i < graph.edgeCount(); i++) {
        ids.push(i);
    }
    DynArray<int> temp;
    temp.resize(ids.size(), 0);
    EdgeSorter::sort(graph, ids, temp, 0, ids.size() - 1);
    return ids;
}

AlgoResult GraphAlgorithms::kruskal(const Graph& graph, bool record) {
    AlgoResult result;
    Recorder rec(graph, result, record);
    if (graph.isDirected()) {
        result.ok = false;
        result.message = "A spanning tree needs an undirected graph.";
        return result;
    }
    int n = graph.vertexCount();
    DynArray<int> sorted = sortEdgesByWeight(graph);
    UnionFind sets(n);
    for (int v = 0; v < n; v++) {
        rec.value[v] = v;
    }
    rec.listName = "Streets by cost";
    rec.listHoldsEdges = true;
    for (int i = 0; i < sorted.size() && rec.on; i++) {
        rec.list.push(sorted[i]);
        rec.listKey.push(graph.edge(sorted[i]).weight);
    }
    rec.add("Sort every street by cost. Each district starts in its own group.", -1, -1);

    for (int i = 0; i < sorted.size() && result.edges.size() < n - 1; i++) {
        int e = sorted[i];
        const Edge& edge = graph.edge(e);
        bool joins = sets.find(edge.from) != sets.find(edge.to);
        int answer = 0;
        if (joins) {
            answer = 1;
        }
        rec.edgeMark[e] = Mark::CURRENT;
        rec.ask("Street " + rec.street(e) + " costs " + to_string(edge.weight) + ". Build it?",
                Ask::ACCEPT_SKIP, Recorder::one(answer));
        if (rec.on) {
            rec.list.removeAt(0);
            rec.listKey.removeAt(0);
        }
        if (joins) {
            sets.unite(edge.from, edge.to);
            result.edges.push(e);
            result.total += edge.weight;
            rec.edgeMark[e] = Mark::ACCEPTED;
            for (int v = 0; v < n && rec.on; v++) {
                rec.value[v] = sets.find(v);
            }
            rec.add("Build " + rec.street(e) + ": it joins two different groups. Total cost " +
                    to_string(result.total) + ".", -1, e);
        } else {
            rec.edgeMark[e] = Mark::REJECTED;
            rec.add("Skip " + rec.street(e) + ": both ends are already in one group, so it would close a loop.", -1, e);
        }
    }

    result.flag = (result.edges.size() == n - 1) || n == 0;
    if (result.flag) {
        result.message = "Minimum spanning tree: " + to_string(result.edges.size()) +
                         " streets, total cost " + to_string(result.total) + ".";
    } else {
        result.message = "The map is not connected: this is a minimum spanning forest of cost " +
                         to_string(result.total) + ".";
    }
    rec.add(result.message, -1, -1);
    return result;
}

// ---------------------------------------------------------------- Prim

AlgoResult GraphAlgorithms::prim(const Graph& graph, int start, bool record) {
    AlgoResult result;
    Recorder rec(graph, result, record);
    if (graph.isDirected()) {
        result.ok = false;
        result.message = "A spanning tree needs an undirected graph.";
        return result;
    }
    int n = graph.vertexCount();
    DynArray<int> inTree;
    inTree.resize(n, 0);
    MinHeap heap;   // (weight, street) for every street that leaves the tree
    rec.listName = "Min-heap (cost, street)";
    rec.listHoldsEdges = true;

    for (int round = -1; round < n; round++) {
        int s = round;
        if (round == -1) {
            s = start;
        }
        if (inTree[s] == 1) {
            continue;
        }
        // Add s to the tree and offer every street that leaves it.
        int u = s;
        while (true) {
            inTree[u] = 1;
            result.order.push(u);
            rec.vertexMark[u] = Mark::DONE;
            const DynArray<Link>& links = graph.links(u);
            for (int i = 0; i < links.size(); i++) {
                if (inTree[links[i].to] == 0) {
                    heap.push(graph.edge(links[i].edge).weight, links[i].edge);
                    rec.edgeMark[links[i].edge] = Mark::FRONTIER;
                }
            }
            rec.setHeap(heap);
            if (u == s) {
                if (round == -1) {
                    rec.add("Start the tree at " + rec.name(s) + ". Its streets go into the heap.", s, -1);
                } else {
                    rec.add("Nothing else connects. Start a new tree at " + rec.name(s) + ".", s, -1);
                }
            }

            // Find the cheapest street that still leaves the tree.
            int chosen = -1;
            while (!heap.empty() && chosen == -1) {
                int e = heap.topValue();
                const Edge& edge = graph.edge(e);
                if (inTree[edge.from] == 1 && inTree[edge.to] == 1) {
                    int key;
                    int item;
                    heap.pop(key, item);
                    rec.edgeMark[e] = Mark::REJECTED;
                    rec.setHeap(heap);
                    rec.add("Skip " + rec.street(e) + ": both ends are already in the tree.", -1, e);
                    continue;
                }
                chosen = e;
            }
            if (chosen == -1) {
                break;
            }
            rec.ask("Which street is the cheapest way to grow the tree?", Ask::PICK_EDGE, Recorder::one(chosen));
            int key;
            int item;
            heap.pop(key, item);
            const Edge& edge = graph.edge(chosen);
            u = edge.to;
            if (inTree[u] == 1) {
                u = edge.from;
            }
            result.edges.push(chosen);
            result.total += edge.weight;
            result.parent[u] = graph.otherEnd(chosen, u);
            result.parentEdge[u] = chosen;
            rec.edgeMark[chosen] = Mark::ACCEPTED;
            rec.vertexMark[u] = Mark::CURRENT;
            rec.setHeap(heap);
            rec.add("Take " + rec.street(chosen) + " (" + to_string(edge.weight) + "). " + rec.name(u) +
                    " joins the tree. Total cost " + to_string(result.total) + ".", u, chosen);
        }
    }

    result.flag = (result.edges.size() == n - 1) || n == 0;
    if (result.flag) {
        result.message = "Minimum spanning tree: " + to_string(result.edges.size()) +
                         " streets, total cost " + to_string(result.total) + ".";
    } else {
        result.message = "The map is not connected: this is a minimum spanning forest of cost " +
                         to_string(result.total) + ".";
    }
    rec.add(result.message, -1, -1);
    return result;
}

// ---------------------------------------------------------------- Kahn topological sort

AlgoResult GraphAlgorithms::kahn(const Graph& graph, const DynArray<int>& picks, bool record) {
    AlgoResult result;
    Recorder rec(graph, result, record);
    if (!graph.isDirected()) {
        result.ok = false;
        result.message = "Topological order needs a directed graph.";
        return result;
    }
    int n = graph.vertexCount();
    DynArray<int> blockers;   // in-degree of each job among the jobs not done yet
    blockers.resize(n, 0);
    for (int e = 0; e < graph.edgeCount(); e++) {
        blockers[graph.edge(e).to]++;
    }
    // 'ready' works as a queue on an array: jobs before 'head' are already taken.
    DynArray<int> ready;
    int head = 0;
    for (int v = 0; v < n; v++) {
        rec.value[v] = blockers[v];
        if (blockers[v] == 0) {
            ready.push(v);
            rec.vertexMark[v] = Mark::FRONTIER;
        }
    }
    rec.listName = "Ready (no blockers)";
    for (int i = head; i < ready.size(); i++) {
        rec.list.push(ready[i]);
    }
    rec.add("Count the blockers (incoming streets) of every job. Jobs with none are ready.", -1, -1);

    while (head < ready.size()) {
        DynArray<int> choices;
        for (int i = head; i < ready.size() && rec.on; i++) {
            choices.push(ready[i]);
        }
        rec.ask("Which job goes next? Any ready job is a valid choice.", Ask::PICK_VERTEX, choices);
        // Use the player's pick if it is ready, otherwise the front of the queue.
        int place = head;
        int step = result.order.size();
        if (step < picks.size()) {
            for (int i = head; i < ready.size(); i++) {
                if (ready[i] == picks[step]) {
                    place = i;
                }
            }
        }
        ready.swapAt(place, head);
        int u = ready[head];
        head++;
        result.order.push(u);
        result.group[u] = result.order.size() - 1;
        rec.vertexMark[u] = Mark::CURRENT;

        string freed;
        const DynArray<Link>& links = graph.links(u);
        for (int i = 0; i < links.size(); i++) {
            int v = links[i].to;
            blockers[v]--;
            rec.value[v] = blockers[v];
            rec.edgeMark[links[i].edge] = Mark::DONE;
            if (blockers[v] == 0) {
                ready.push(v);
                rec.vertexMark[v] = Mark::FRONTIER;
                if (!freed.empty()) {
                    freed += ", ";
                }
                freed += rec.name(v);
            }
        }
        rec.list.clear();
        for (int i = head; i < ready.size() && rec.on; i++) {
            rec.list.push(ready[i]);
        }
        string note = "Job " + to_string(result.order.size()) + ": " + rec.name(u) + ".";
        if (!freed.empty()) {
            note += " Now ready: " + freed + ".";
        }
        rec.add(note, u, -1);
        rec.vertexMark[u] = Mark::ACCEPTED;
    }

    if (result.order.size() < n) {
        result.flag = true;
        for (int v = 0; v < n; v++) {
            if (rec.vertexMark[v] != Mark::ACCEPTED) {
                rec.vertexMark[v] = Mark::REJECTED;
                result.vertices.push(v);
            }
        }
        result.message = "Only " + to_string(result.order.size()) + " of " + to_string(n) +
                         " jobs could be ordered. A directed cycle blocks the rest: no order exists.";
    } else {
        result.message = "Valid order for all " + to_string(n) + " jobs.";
    }
    rec.add(result.message, -1, -1);
    return result;
}

// ---------------------------------------------------------------- bipartite check

AlgoResult GraphAlgorithms::bipartite(const Graph& graph, bool record) {
    AlgoResult result;
    Recorder rec(graph, result, record);
    if (graph.isDirected()) {
        result.ok = false;
        result.message = "The two-crew check is for undirected graphs.";
        return result;
    }
    int n = graph.vertexCount();
    rec.value.resize(0, 0);
    rec.value.resize(n, -1);
    rec.listName = "Queue";
    result.flag = true;

    for (int s = 0; s < n && result.flag; s++) {
        if (result.group[s] != -1) {
            continue;
        }
        Queue<int> queue;
        result.group[s] = 0;
        rec.value[s] = 0;
        rec.vertexMark[s] = Mark::FRONTIER;
        queue.enqueue(s);
        if (rec.on) {
            rec.list = queue.items();
        }
        rec.add(rec.name(s) + " starts crew A.", s, -1);

        while (!queue.empty() && result.flag) {
            int u = queue.dequeue();
            result.order.push(u);
            rec.vertexMark[u] = Mark::CURRENT;
            if (rec.on) {
                rec.list = queue.items();
            }
            const DynArray<Link>& links = graph.links(u);
            for (int i = 0; i < links.size() && result.flag; i++) {
                int v = links[i].to;
                int e = links[i].edge;
                if (result.group[v] == -1) {
                    int crew = 1 - result.group[u];
                    rec.edgeMark[e] = Mark::CURRENT;
                    rec.ask(rec.name(v) + " is linked to " + rec.name(u) + ". Which crew must " +
                            rec.name(v) + " join?", Ask::GROUP, Recorder::one(crew));
                    result.group[v] = crew;
                    result.parent[v] = u;
                    result.parentEdge[v] = e;
                    rec.value[v] = crew;
                    rec.vertexMark[v] = Mark::FRONTIER;
                    rec.edgeMark[e] = Mark::DONE;
                    queue.enqueue(v);
                    if (rec.on) {
                        rec.list = queue.items();
                    }
                    string crewName = "A";
                    if (crew == 1) {
                        crewName = "B";
                    }
                    rec.add(rec.name(v) + " joins crew " + crewName + ", the opposite of " + rec.name(u) + ".", v, e);
                } else if (result.group[v] == result.group[u]) {
                    // Every street that joins two people of the same crew is a valid answer.
                    DynArray<int> conflicts;
                    for (int k = 0; k < graph.edgeCount(); k++) {
                        const Edge& edge = graph.edge(k);
                        if (result.group[edge.from] != -1 && result.group[edge.from] == result.group[edge.to]) {
                            conflicts.push(k);
                        }
                    }
                    rec.ask("Two linked people are now in the same crew. Click the street that breaks the split.",
                            Ask::PICK_EDGE, conflicts);
                    result.flag = false;
                    result.badEdge = e;
                    rec.edgeMark[e] = Mark::REJECTED;
                    rec.vertexMark[u] = Mark::REJECTED;
                    rec.vertexMark[v] = Mark::REJECTED;
                    rec.add("Conflict on " + rec.street(e) + ": both ends need the same crew. "
                            "There is an odd loop, so two crews are impossible.", v, e);
                }
            }
            if (result.flag) {
                rec.vertexMark[u] = Mark::DONE;
            }
        }
    }

    if (result.flag) {
        result.message = "Two crews work: no street links two people of the same crew.";
    } else {
        result.message = "Not bipartite: street " + rec.street(result.badEdge) + " links two people of the same crew.";
    }
    rec.add(result.message, -1, -1);
    return result;
}

// ---------------------------------------------------------------- bridges and articulation points

// Depth-first search with discovery times and low-link values.
// It uses its own stack of frames instead of recursion, so a long chain of districts
// cannot overflow the call stack. The steps come out in the same order as the recursive form.
class BridgeFinder {
public:
    struct Frame {
        int u;          // district being explored
        int cameFrom;   // street used to reach it, -1 for the start
        int next;       // next adjacency entry to look at
        int children;   // DFS-tree children found so far
    };

    const Graph& graph;
    Recorder& rec;
    AlgoResult& result;
    DynArray<int> isCut;
    int time;

    BridgeFinder(const Graph& g, Recorder& recorder, AlgoResult& output) : graph(g), rec(recorder), result(output) {
        isCut.resize(g.vertexCount(), 0);
        time = 0;
    }

    void enter(DynArray<Frame>& stack, int u, int cameFrom) {
        time++;
        result.disc[u] = time;
        result.low[u] = time;
        rec.value[u] = time;
        rec.value2[u] = time;
        rec.vertexMark[u] = Mark::CURRENT;
        rec.add("Enter " + rec.name(u) + ": discovery time = low = " + to_string(time) + ".", u, cameFrom);
        Frame frame;
        frame.u = u;
        frame.cameFrom = cameFrom;
        frame.next = 0;
        frame.children = 0;
        stack.push(frame);
    }

    void visit(int start) {
        DynArray<Frame> stack;
        enter(stack, start, -1);
        while (!stack.empty()) {
            int top = stack.size() - 1;
            int u = stack[top].u;
            const DynArray<Link>& links = graph.links(u);
            if (stack[top].next < links.size()) {
                int v = links[stack[top].next].to;
                int e = links[stack[top].next].edge;
                stack[top].next++;
                if (e == stack[top].cameFrom) {
                    continue;
                }
                if (result.disc[v] == 0) {
                    stack[top].children++;
                    result.parent[v] = u;
                    result.parentEdge[v] = e;
                    rec.edgeMark[e] = Mark::DONE;
                    enter(stack, v, e);
                } else if (result.disc[v] < result.disc[u]) {
                    // A street back to an earlier district: u can climb up to v's time.
                    if (result.disc[v] < result.low[u]) {
                        result.low[u] = result.disc[v];
                    }
                    rec.value2[u] = result.low[u];
                    rec.edgeMark[e] = Mark::FRONTIER;
                    rec.add(rec.name(u) + " has a back street to " + rec.name(v) + ": low = " +
                            to_string(result.low[u]) + ".", u, e);
                }
                continue;
            }
            // Every street of u is done: leave u and report back to its parent.
            Frame done = stack.pop();
            if (done.cameFrom == -1 && done.children > 1) {
                isCut[u] = 1;
                rec.add(rec.name(u) + " is the start and has " + to_string(done.children) +
                        " separate branches, so it is a weak point.", u, -1);
            }
            rec.vertexMark[u] = Mark::DONE;
            if (stack.empty()) {
                break;
            }
            int p = stack.back().u;
            int pCameFrom = stack.back().cameFrom;
            int v = u;
            int e = done.cameFrom;
            if (result.low[v] < result.low[p]) {
                result.low[p] = result.low[v];
            }
            rec.value2[p] = result.low[p];
            rec.vertexMark[p] = Mark::CURRENT;
            string note = "Back at " + rec.name(p) + ": low = " + to_string(result.low[p]) + ".";
            if (result.low[v] > result.disc[p]) {
                result.edges.push(e);
                rec.edgeMark[e] = Mark::REJECTED;
                note += " low(" + rec.name(v) + ") = " + to_string(result.low[v]) + " > disc(" + rec.name(p) +
                        ") = " + to_string(result.disc[p]) + ", so " + rec.street(e) + " is a bridge.";
            }
            if (pCameFrom != -1 && result.low[v] >= result.disc[p]) {
                isCut[p] = 1;
                note += " " + rec.name(v) + " cannot reach above " + rec.name(p) + ", so " + rec.name(p) +
                        " is a weak point.";
            }
            rec.add(note, p, e);
        }
    }
};

AlgoResult GraphAlgorithms::bridges(const Graph& graph, bool record) {
    AlgoResult result;
    Recorder rec(graph, result, record);
    if (graph.isDirected()) {
        result.ok = false;
        result.message = "Bridges and weak points are found here in undirected graphs.";
        return result;
    }
    int n = graph.vertexCount();
    result.disc.resize(n, 0);
    result.low.resize(n, 0);
    BridgeFinder finder(graph, rec, result);
    for (int s = 0; s < n; s++) {
        if (result.disc[s] == 0) {
            finder.visit(s);
        }
    }
    for (int v = 0; v < n; v++) {
        if (finder.isCut[v] == 1) {
            result.vertices.push(v);
            rec.vertexMark[v] = Mark::REJECTED;
        }
    }
    result.message = to_string(result.vertices.size()) + " weak districts and " +
                     to_string(result.edges.size()) + " bridge streets.";
    rec.add(result.message, -1, -1);
    return result;
}

// ---------------------------------------------------------------- Edmonds-Karp

AlgoResult GraphAlgorithms::edmondsKarp(const Graph& graph, int source, int sink, bool record) {
    AlgoResult result;
    Recorder rec(graph, result, record);
    if (!graph.isDirected()) {
        result.ok = false;
        result.message = "Maximum flow needs a directed capacity network.";
        return result;
    }
    int n = graph.vertexCount();
    int m = graph.edgeCount();
    result.flow.resize(m, 0);
    // Incoming streets, so the search can also walk a reverse (residual) street.
    DynArray<DynArray<int>> incoming;
    for (int v = 0; v < n; v++) {
        incoming.push(DynArray<int>());
    }
    for (int e = 0; e < m; e++) {
        incoming[graph.edge(e).to].push(e);
    }
    rec.add("Every street starts with flow 0. Find the shortest route that still has space.", source, -1);

    DynArray<int> seen;
    while (true) {
        // Breadth-first search in the residual network.
        seen.resize(0, 0);
        seen.resize(n, 0);
        DynArray<int> viaEdge;
        viaEdge.resize(n, -1);
        Queue<int> queue;
        queue.enqueue(source);
        seen[source] = 1;
        while (!queue.empty() && seen[sink] == 0) {
            int u = queue.dequeue();
            const DynArray<Link>& links = graph.links(u);
            for (int i = 0; i < links.size(); i++) {
                int e = links[i].edge;
                int v = links[i].to;
                if (seen[v] == 0 && graph.edge(e).capacity - result.flow[e] > 0) {
                    seen[v] = 1;
                    viaEdge[v] = e;
                    queue.enqueue(v);
                }
            }
            for (int i = 0; i < incoming[u].size(); i++) {
                int e = incoming[u][i];
                int v = graph.edge(e).from;
                if (seen[v] == 0 && result.flow[e] > 0) {
                    seen[v] = 1;
                    viaEdge[v] = e;
                    queue.enqueue(v);
                }
            }
        }
        if (seen[sink] == 0) {
            break;
        }

        // Walk back from the sink to collect the path and its bottleneck.
        DynArray<int> path;
        DynArray<int> space;
        int bottleneck = INF;
        int walk = sink;
        while (walk != source) {
            int e = viaEdge[walk];
            int left = 0;
            int previous = 0;
            if (graph.edge(e).to == walk) {
                left = graph.edge(e).capacity - result.flow[e];
                previous = graph.edge(e).from;
            } else {
                left = result.flow[e];
                previous = graph.edge(e).to;
            }
            path.push(e);
            space.push(left);
            if (left < bottleneck) {
                bottleneck = left;
            }
            walk = previous;
        }
        path.reverse();
        space.reverse();

        for (int e = 0; e < m; e++) {
            if (result.flow[e] > 0) {
                rec.edgeMark[e] = Mark::DONE;
            } else {
                rec.edgeMark[e] = Mark::UNSEEN;
            }
        }
        DynArray<int> limits;
        for (int i = 0; i < path.size(); i++) {
            rec.edgeMark[path[i]] = Mark::CURRENT;
            if (space[i] == bottleneck) {
                limits.push(path[i]);
            }
        }
        rec.add("Shortest route with space left: " + to_string(path.size()) + " streets.", sink, -1);
        rec.ask("Which street limits this route? (smallest space left)", Ask::PICK_EDGE, limits);

        walk = sink;
        while (walk != source) {
            int e = viaEdge[walk];
            if (graph.edge(e).to == walk) {
                result.flow[e] += bottleneck;
                walk = graph.edge(e).from;
            } else {
                result.flow[e] -= bottleneck;
                walk = graph.edge(e).to;
            }
            rec.edgeValue[e] = result.flow[e];
        }
        result.total += bottleneck;
        rec.add("Push " + to_string(bottleneck) + " more along it. Total flow " + to_string(result.total) + ".", sink, -1);
    }

    // The districts still reachable form the source side of a minimum cut.
    for (int v = 0; v < n; v++) {
        result.group[v] = seen[v];
        if (seen[v] == 1) {
            result.vertices.push(v);
            rec.vertexMark[v] = Mark::DONE;
        } else {
            rec.vertexMark[v] = Mark::UNSEEN;
        }
    }
    for (int e = 0; e < m; e++) {
        const Edge& edge = graph.edge(e);
        if (seen[edge.from] == 1 && seen[edge.to] == 0) {
            result.edges.push(e);
            result.cutCapacity += edge.capacity;
            rec.edgeMark[e] = Mark::REJECTED;
        } else if (result.flow[e] > 0) {
            rec.edgeMark[e] = Mark::DONE;
        } else {
            rec.edgeMark[e] = Mark::UNSEEN;
        }
    }
    result.flag = (result.total == result.cutCapacity);
    result.message = "Max flow " + to_string(result.total) + " = min cut " + to_string(result.cutCapacity) +
                     ". No route with space is left.";
    rec.add(result.message, -1, -1);
    return result;
}

// ---------------------------------------------------------------- helpers

DynArray<int> GraphAlgorithms::pathTo(const AlgoResult& result, int target) {
    DynArray<int> path;
    if (target < 0 || target >= result.dist.size() || result.dist[target] == INF) {
        return path;
    }
    int walk = target;
    // The size limit stops the walk if a negative cycle broke the parent links.
    while (walk != -1 && path.size() <= result.dist.size()) {
        path.push(walk);
        walk = result.parent[walk];
    }
    path.reverse();
    return path;
}

int GraphAlgorithms::countComponents(const Graph& graph, int skipVertex, int skipEdge) {
    UnionFind sets(graph.vertexCount());
    for (int e = 0; e < graph.edgeCount(); e++) {
        const Edge& edge = graph.edge(e);
        if (e == skipEdge || edge.from == skipVertex || edge.to == skipVertex) {
            continue;
        }
        sets.unite(edge.from, edge.to);
    }
    int count = sets.setCount();
    if (skipVertex != -1) {
        count--;   // the removed district is not an area of its own
    }
    return count;
}
