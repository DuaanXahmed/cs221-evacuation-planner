// queue.h - circular array queue (Duaan). It is a template, so all the code is in this header.
//
// WHAT A QUEUE IS:
//   A line of items, like people waiting at a counter. Add at the BACK (enqueue),
//   take from the FRONT (dequeue). First In, First Out = FIFO.
//
// WHY "CIRCULAR":
//   front and rear move forward through the array. When one reaches the end, it jumps back
//   to index 0 (that is what "% CAP" does). So the free slots at the start get used again
//   and the array never has to be shifted.
//   Example with CAP = 4: rear goes 0, 1, 2, 3, then (3 + 1) % 4 = 0 again.
//
// Used for: BFS (Graph::bfsReachable).
#ifndef QUEUE_H
#define QUEUE_H

template <typename T, int CAP = 1000>
class Queue {
private:
    T items[CAP];
    int front;               // index of the first item
    int rear;                // index where the next item will be written
    int count;               // number of items in the queue (tells "empty" and "full" apart)

public:
    Queue() : front(0), rear(0), count(0) {}   // starts empty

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
        front = (front + 1) % CAP;       // the next item is now the front (wraps around too)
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
