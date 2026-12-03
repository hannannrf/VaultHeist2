#pragma once
#include "DynArray.h"

// UnionFind (disjoint sets) with path compression and union by rank.
// Kruskal uses it to see if an edge would join two vertices that are already connected.
class UnionFind {
public:
    UnionFind(int count) {
        parent.resize(count, 0);
        rank.resize(count, 0);
        for (int i = 0; i < count; i++) {
            parent[i] = i;
        }
        sets = count;
    }

    int find(int item) {
        int root = item;
        while (parent[root] != root) {
            root = parent[root];
        }
        // Path compression: point every item on the way straight at the root.
        while (parent[item] != root) {
            int next = parent[item];
            parent[item] = root;
            item = next;
        }
        return root;
    }

    // Joins the two sets. Returns false if a and b were already in the same set.
    bool unite(int a, int b) {
        int rootA = find(a);
        int rootB = find(b);
        if (rootA == rootB) {
            return false;
        }
        if (rank[rootA] < rank[rootB]) {
            parent[rootA] = rootB;
        } else if (rank[rootA] > rank[rootB]) {
            parent[rootB] = rootA;
        } else {
            parent[rootB] = rootA;
            rank[rootA]++;
        }
        sets--;
        return true;
    }

    int setCount() const { return sets; }

private:
    DynArray<int> parent;
    DynArray<int> rank;
    int sets;
};
