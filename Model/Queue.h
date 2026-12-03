#pragma once
#include "DynArray.h"

// Queue: first in, first out. Built on a linked list with front and back pointers.
template <typename T>
class Queue {
public:
    Queue() {
        front = nullptr;
        back = nullptr;
        count = 0;
    }

    ~Queue() {
        clear();
    }

    void enqueue(const T& value) {
        Node* node = new Node;
        node->value = value;
        node->next = nullptr;
        if (back == nullptr) {
            front = node;
            back = node;
        } else {
            back->next = node;
            back = node;
        }
        count++;
    }

    T dequeue() {
        Node* old = front;
        T value = old->value;
        front = old->next;
        if (front == nullptr) {
            back = nullptr;
        }
        delete old;
        count--;
        return value;
    }

    T& peek() { return front->value; }
    bool empty() const { return front == nullptr; }
    int size() const { return count; }

    // Copy of the contents from front to back, so the state panel can show them.
    DynArray<T> items() const {
        DynArray<T> result;
        Node* node = front;
        while (node != nullptr) {
            result.push(node->value);
            node = node->next;
        }
        return result;
    }

    void clear() {
        while (front != nullptr) {
            Node* next = front->next;
            delete front;
            front = next;
        }
        back = nullptr;
        count = 0;
    }

private:
    struct Node {
        T value;
        Node* next;
    };
    Node* front;
    Node* back;
    int count;

    // The queue owns its nodes, so it must not be copied.
    Queue(const Queue&);
    Queue& operator=(const Queue&);
};
