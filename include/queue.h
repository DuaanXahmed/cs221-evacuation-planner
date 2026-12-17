// queue.h - circular array queue (Duaan). It is a template, so all the code is in this header.
// Used for: BFS (Graph::bfsReachable).
#ifndef QUEUE_H
#define QUEUE_H

template <typename T, int CAP = 1000>
class Queue {
private:
    T items[CAP];
    int front;               // index of the first item
    int rear;                // index where the next item will be written
    int count;               // number of items in the queue

public:
    Queue() : front(0), rear(0), count(0) {}

    // Add x at the back. Returns false if full.                   O(1)
    bool enqueue(const T& x) {
        if (isFull()) return false;
        items[rear] = x;
        rear = (rear + 1) % CAP;         // wrap around to index 0 after the last slot
        count++;
        return true;
    }

    // Remove the front item into `out`. Returns false if empty.   O(1)
    bool dequeue(T& out) {
        if (isEmpty()) return false;
        out = items[front];
        front = (front + 1) % CAP;
        count--;
        return true;
    }

    // Look at the front item without removing it.                 O(1)
    bool peek(T& out) const {
        if (isEmpty()) return false;
        out = items[front];
        return true;
    }

    bool isEmpty() const { return count == 0; }
    bool isFull() const  { return count == CAP; }
    int  size() const    { return count; }
    void clear()         { front = 0; rear = 0; count = 0; }
};

#endif
