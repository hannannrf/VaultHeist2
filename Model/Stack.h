#pragma once
#include "DynArray.h"

// Stack: last in, first out. Built on a linked list (STL is not allowed).
template <typename T>
class Stack {
public:
    Stack() {
        top = nullptr;
        count = 0;
    }

    ~Stack() {
        clear();
    }

    void push(const T& value) {
        Node* node = new Node;
        node->value = value;
        node->next = top;
        top = node;
        count++;
    }

    T pop() {
        Node* old = top;
        T value = old->value;
        top = old->next;
        delete old;
        count--;
        return value;
    }

    T& peek() { return top->value; }
    bool empty() const { return top == nullptr; }
    int size() const { return count; }

    // Copy of the contents from top to bottom, so the state panel can show them.
    DynArray<T> items() const {
        DynArray<T> result;
        Node* node = top;
        while (node != nullptr) {
            result.push(node->value);
            node = node->next;
        }
        return result;
    }

    void clear() {
        while (top != nullptr) {
            Node* next = top->next;
            delete top;
            top = next;
        }
        count = 0;
    }

private:
    struct Node {
        T value;
        Node* next;
    };
    Node* top;
    int count;

    // The stack owns its nodes, so it must not be copied.
    Stack(const Stack&);
    Stack& operator=(const Stack&);
};
