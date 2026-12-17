// stack.h - array stack (Duaan). It is a template, so all the code is in this header.
//
// WHAT A STACK IS:
//   A pile of items. You can only add (push) or take (pop) at the TOP.
//   The last item put in is the first item taken out: LIFO = Last In, First Out.
//   Example: push 1, push 2, push 3  ->  pop gives 3, then 2, then 1.
//
// Used for: rebuilding a route (Graph::buildPath) and the undo history (main.cpp).
//
// "template <typename T, int CAP>" means one Stack code works for any item type T
// (int, UndoAction, ...) and any size CAP. Example: Stack<int, 500> holds up to 500 ints.
#ifndef STACK_H
#define STACK_H

template <typename T, int CAP = 1000>
class Stack {
private:
    T items[CAP];            // the items; items[0] is the bottom
    int topIndex;            // index of the top item, -1 when the stack is empty

public:
    Stack() : topIndex(-1) {}   // starts empty

    // Put x on top. Returns false if the stack is full.          O(1)
    bool push(const T& x) {
        if (isFull()) return false;
        topIndex++;              // move the top up one place ...
        items[topIndex] = x;     // ... and store x there
        return true;
    }

    // Take the top item out into `out`. Returns false if empty.   O(1)
    bool pop(T& out) {
        if (isEmpty()) return false;
        out = items[topIndex];   // copy the top item out ...
        topIndex--;              // ... and move the top down (the item is now "gone")
        return true;
    }

    // Look at the top item without removing it.                  O(1)
    bool peek(T& out) const {
        if (isEmpty()) return false;
        out = items[topIndex];
        return true;
    }

    bool isEmpty() const { return topIndex == -1; }
    bool isFull() const  { return topIndex == CAP - 1; }   // top is at the last slot
    int  size() const    { return topIndex + 1; }          // e.g. top at index 2 -> 3 items
    void clear()         { topIndex = -1; }
};

#endif
