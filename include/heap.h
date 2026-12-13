// heap.h - max binary heap of incidents (Duaan)
#ifndef HEAP_H
#define HEAP_H

#include "models.h"

// Priority rule: severity * 1000 + people (severity always dominates).
// Tie -> earlier timeReceived goes first.
int computePriority(int severity, int people);

class IncidentHeap {
private:
    Incident* data[MAX_INCIDENTS];   // pointers into CampusData::incidents
    int count;

    static bool higher(const Incident* a, const Incident* b);  // applies the rule
    void heapifyUp(int i);
    void heapifyDown(int i);

public:
    IncidentHeap();

    bool insert(Incident* inc);                 // O(log n)
    Incident* extractMax();                     // O(log n), nullptr if empty
    Incident* peek() const;                     // nullptr if empty
    bool updatePriority(const std::string& id, int newPriority);  // O(n) find + O(log n)
    bool removeById(const std::string& id);     // for cancel
    void rebuild();                             // O(n) build-heap

    bool isEmpty() const;
    int  size() const;
    void print() const;
};

#endif
