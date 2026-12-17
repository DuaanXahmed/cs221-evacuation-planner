// heap.h - max binary heap of incidents (Duaan)
//
// WHAT IT IS:
//   A priority queue: the MOST URGENT incident is always on top, ready to be taken out.
//   It is a binary tree stored in an array (no pointers between nodes needed):
//     children of index i are 2i+1 and 2i+2, and the parent of i is (i-1)/2.
//   "Max heap" = every parent is at least as urgent as its children.
//   Insert and take-out are O(log n), because an item moves at most one level per step.
#ifndef HEAP_H
#define HEAP_H

#include <string>
#include "models.h"

// Order rule (used by higher()): higher severity first; same severity -> more people affected first;
// still equal -> earlier timeReceived first.
// computePriority() = severity * 1000 + affected, only for printing.
int computePriority(int severity, int affected);

class IncidentHeap {
private:
    Incident* data[MAX_INCIDENTS];   // pointers into CampusData::incidents (the heap does not copy incidents)
    int count;                       // number of incidents in the heap

    static bool higher(const Incident* a, const Incident* b);  // applies the order rule
    void heapifyUp(int i);                                     // move item i up to its right place
    void heapifyDown(int i);                                   // move item i down to its right place

public:
    IncidentHeap();

    bool insert(Incident* inc);                 // O(log n)
    Incident* extractMax();                     // O(log n), nullptr if empty
    Incident* peek() const;                     // nullptr if empty
    bool updatePriority(int incidentId, int newSeverity, int newAffected);  // O(n) find + O(log n)
    bool removeById(int incidentId);            // for cancel
    void rebuild();                             // O(n) build-heap

    bool isEmpty() const;
    int  size() const;
    void print() const;                         // most urgent first, without changing the heap
};

#endif
