// stack.h - array stack template (Duaan). Templates: write bodies in THIS file.
#ifndef STACK_H
#define STACK_H

template <typename T, int CAP = 1000>
class Stack {
private:
    T items[CAP];
    int topIndex;

public:
    Stack();
    bool push(const T& x);       // false if full
    bool pop(T& out);            // false if empty
    bool peek(T& out) const;
    bool isEmpty() const;
    bool isFull() const;
    int  size() const;
    void clear();
};

// TODO (Duaan): member function bodies below, e.g.
// template <typename T, int CAP> Stack<T, CAP>::Stack() : topIndex(-1) {}

#endif
