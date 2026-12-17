// stack.h - array stack (Duaan). It is a template, so all the code is in this header.
// Used for: rebuilding a route (Graph::buildPath) and the undo history (main.cpp).
#ifndef STACK_H
#define STACK_H

template <typename T, int CAP = 1000>
class Stack {
private:
    T items[CAP];
    int topIndex;            // index of the top item, -1 when the stack is empty

public:
    Stack() : topIndex(-1) {}

    // Put x on top. Returns false if the stack is full.          O(1)
    bool push(const T& x) {
        if (isFull()) return false;
        topIndex++;
        items[topIndex] = x;
        return true;
    }

    // Take the top item out into `out`. Returns false if empty.   O(1)
    bool pop(T& out) {
        if (isEmpty()) return false;
        out = items[topIndex];
        topIndex--;
        return true;
    }

    // Look at the top item without removing it.                  O(1)
    bool peek(T& out) const {
        if (isEmpty()) return false;
        out = items[topIndex];
        return true;
    }

    bool isEmpty() const { return topIndex == -1; }
    bool isFull() const  { return topIndex == CAP - 1; }
    int  size() const    { return topIndex + 1; }
    void clear()         { topIndex = -1; }
};

#endif
