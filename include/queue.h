// queue.h - circular array queue template (Duaan). Write bodies in THIS file.
#ifndef QUEUE_H
#define QUEUE_H

template <typename T, int CAP = 1000>
class Queue {
private:
    T items[CAP];
    int front, rear, count;

public:
    Queue();
    bool enqueue(const T& x);    // false if full
    bool dequeue(T& out);        // false if empty
    bool peek(T& out) const;
    bool isEmpty() const;
    bool isFull() const;
    int  size() const;
    void clear();
};

// TODO (Duaan): member function bodies below.

#endif
