// heap.h - max binary heap of incidents (Duaan)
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
    Incident* data[MAX_INCIDENTS];   // pointers into CampusData::incidents
    int count;

    static bool higher(const Incident* a, const Incident* b);  // applies the order rule
    void heapifyUp(int i);
    void heapifyDown(int i);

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
    void print() const;
};

#endif
