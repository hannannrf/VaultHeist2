#pragma once
#include "DynArray.h"

// MinHeap: binary min-heap of (key, value) pairs stored in an array.
// Used as the priority queue for Dijkstra (key = distance, value = vertex)
// and Prim (key = weight, value = edge). Equal keys are broken by the smaller
// value, so every run is the same. push and pop are O(log n).
class MinHeap {
public:
    void push(int key, int value) {
        keys.push(key);
        values.push(value);
        siftUp(keys.size() - 1);
    }

    // Removes the smallest pair and returns it through key and value.
    void pop(int& key, int& value) {
        key = keys[0];
        value = values[0];
        int last = keys.size() - 1;
        keys.swapAt(0, last);
        values.swapAt(0, last);
        keys.pop();
        values.pop();
        if (!keys.empty()) {
            siftDown(0);
        }
    }

    int topKey() const { return keys[0]; }
    int topValue() const { return values[0]; }
    bool empty() const { return keys.empty(); }
    int size() const { return keys.size(); }

    // Array order (not sorted), for the state panel.
    int keyAt(int index) const { return keys[index]; }
    int valueAt(int index) const { return values[index]; }

private:
    DynArray<int> keys;
    DynArray<int> values;

    bool less(int a, int b) const {
        if (keys[a] != keys[b]) {
            return keys[a] < keys[b];
        }
        return values[a] < values[b];
    }

    void siftUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (!less(index, parent)) {
                break;
            }
            keys.swapAt(index, parent);
            values.swapAt(index, parent);
            index = parent;
        }
    }

    void siftDown(int index) {
        int count = keys.size();
        while (true) {
            int left = 2 * index + 1;
            int right = left + 1;
            int smallest = index;
            if (left < count && less(left, smallest)) {
                smallest = left;
            }
            if (right < count && less(right, smallest)) {
                smallest = right;
            }
            if (smallest == index) {
                break;
            }
            keys.swapAt(index, smallest);
            values.swapAt(index, smallest);
            index = smallest;
        }
    }
};
