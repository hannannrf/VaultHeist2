#pragma once
// DynArray: a growable array written from scratch (STL is not allowed).
// push is O(1) on average, reading by index is O(1).

template <typename T>
class DynArray {
public:
    DynArray() {
        items = nullptr;
        count = 0;
        capacity = 0;
    }

    DynArray(const DynArray& other) {
        items = nullptr;
        count = 0;
        capacity = 0;
        copyFrom(other);
    }

    DynArray& operator=(const DynArray& other) {
        if (this != &other) {
            count = 0;
            copyFrom(other);
        }
        return *this;
    }

    ~DynArray() {
        delete[] items;
    }

    void push(const T& value) {
        if (count == capacity) {
            grow();
        }
        items[count] = value;
        count++;
    }

    T pop() {
        count--;
        return items[count];
    }

    T& operator[](int index) { return items[index]; }
    const T& operator[](int index) const { return items[index]; }

    T& back() { return items[count - 1]; }
    const T& back() const { return items[count - 1]; }

    int size() const { return count; }
    bool empty() const { return count == 0; }

    void clear() { count = 0; }

    void insertAt(int index, const T& value) {
        if (count == capacity) {
            grow();
        }
        for (int i = count; i > index; i--) {
            items[i] = items[i - 1];
        }
        items[index] = value;
        count++;
    }

    void removeAt(int index) {
        for (int i = index; i < count - 1; i++) {
            items[i] = items[i + 1];
        }
        count--;
    }

    int indexOf(const T& value) const {
        for (int i = 0; i < count; i++) {
            if (items[i] == value) {
                return i;
            }
        }
        return -1;
    }

    bool contains(const T& value) const { return indexOf(value) != -1; }

    void swapAt(int a, int b) {
        T temp = items[a];
        items[a] = items[b];
        items[b] = temp;
    }

    void reverse() {
        int i = 0;
        int j = count - 1;
        while (i < j) {
            swapAt(i, j);
            i++;
            j--;
        }
    }

    // Make the array hold n items. New items get fillValue.
    void resize(int n, const T& fillValue) {
        while (capacity < n) {
            grow();
        }
        for (int i = count; i < n; i++) {
            items[i] = fillValue;
        }
        count = n;
    }

    bool equals(const DynArray& other) const {
        if (count != other.count) {
            return false;
        }
        for (int i = 0; i < count; i++) {
            if (!(items[i] == other.items[i])) {
                return false;
            }
        }
        return true;
    }

private:
    T* items;
    int count;
    int capacity;

    void grow() {
        int newCapacity = 8;
        if (capacity > 0) {
            newCapacity = capacity * 2;
        }
        T* bigger = new T[newCapacity];
        for (int i = 0; i < count; i++) {
            bigger[i] = items[i];
        }
        delete[] items;
        items = bigger;
        capacity = newCapacity;
    }

    void copyFrom(const DynArray& other) {
        while (capacity < other.count) {
            grow();
        }
        for (int i = 0; i < other.count; i++) {
            items[i] = other.items[i];
        }
        count = other.count;
    }
};
