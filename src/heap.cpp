// heap.cpp - max binary heap of incidents (Duaan)
// The heap is stored in an array: children of index i are 2i+1 and 2i+2, parent is (i-1)/2.
// The most urgent incident is always at index 0.
//
// Example array: [I0 sev5, I3 sev4, I8 sev5 ...] is NOT a heap if I8 (sev 5) sits under I3 (sev 4);
// heapifyUp would swap them so the more urgent one is higher.
#include "heap.h"
#include <iostream>
#include "color.h"

int computePriority(int severity, int affected) { return severity * 1000 + affected; }   // e.g. 5, 300 -> 5300

IncidentHeap::IncidentHeap() : count(0) {}

// true if a must be handled before b
bool IncidentHeap::higher(const Incident* a, const Incident* b) {
    if (a->severity != b->severity) return a->severity > b->severity;              // 1) more severe
    if (a->affected != b->affected) return a->affected > b->affected;              // 2) more people
    if (a->timeReceived != b->timeReceived) return a->timeReceived < b->timeReceived; // 3) earlier
    return a->id < b->id;                                                          // 4) smaller id
}

// Move item i up while it is more urgent than its parent.
void IncidentHeap::heapifyUp(int i) {
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!higher(data[i], data[parent])) break;     // parent is more urgent: right place found
        Incident* t = data[i]; data[i] = data[parent]; data[parent] = t;   // swap with the parent
        i = parent;
    }
}

// Move item i down while one of its children is more urgent.
void IncidentHeap::heapifyDown(int i) {
    while (true) {
        int left = 2 * i + 1, right = 2 * i + 2, best = i;
        if (left < count && higher(data[left], data[best])) best = left;      // pick the most urgent of
        if (right < count && higher(data[right], data[best])) best = right;   // i and its two children
        if (best == i) break;                          // i is the most urgent: right place found
        Incident* t = data[i]; data[i] = data[best]; data[best] = t;
        i = best;
    }
}

bool IncidentHeap::insert(Incident* inc) {
    if (inc == nullptr || count == MAX_INCIDENTS) return false;
    data[count] = inc;              // put it at the end ...
    heapifyUp(count);               // ... and let it climb to its place
    count++;
    return true;
}

// Take out the most urgent incident (the top). Returns nullptr if the heap is empty.
Incident* IncidentHeap::extractMax() {
    if (count == 0) return nullptr;
    Incident* top = data[0];
    count--;
    if (count > 0) {
        data[0] = data[count];      // last item goes to the top ...
        heapifyDown(0);             // ... and sinks to its place
    }
    return top;
}

Incident* IncidentHeap::peek() const { return count == 0 ? nullptr : data[0]; }

// Change an incident's severity/people and move it to its new place in the heap.
bool IncidentHeap::updatePriority(int incidentId, int newSeverity, int newAffected) {
    for (int i = 0; i < count; i++) {                  // O(n): find it first
        if (data[i]->id != incidentId) continue;
        data[i]->severity = newSeverity;
        data[i]->affected = newAffected;
        data[i]->priority = computePriority(newSeverity, newAffected);
        heapifyUp(i);               // it may now be more urgent ...
        heapifyDown(i);             // ... or less urgent (only one of these moves it)
        return true;
    }
    return false;
}

// Remove one incident from anywhere in the heap (used when it is cancelled or given a chosen team).
bool IncidentHeap::removeById(int incidentId) {
    for (int i = 0; i < count; i++) {
        if (data[i]->id != incidentId) continue;
        count--;
        if (i != count) {           // fill the hole with the last item and fix its place
            data[i] = data[count];
            heapifyUp(i);
            heapifyDown(i);
        }
        return true;
    }
    return false;
}

// Make the whole array a heap again: fix every parent from the last parent up to the root.
void IncidentHeap::rebuild() {      // bottom-up build-heap: O(n)
    for (int i = count / 2 - 1; i >= 0; i--) heapifyDown(i);
}

bool IncidentHeap::isEmpty() const { return count == 0; }
int  IncidentHeap::size() const { return count; }

void IncidentHeap::print() const {  // prints in dispatch order without changing this heap
    TextColour tc(C_HEAP);   // output of this function is in the heap colour
    if (count == 0) {
        std::cout << "  (no incidents waiting)\n";
        return;
    }
    IncidentHeap copy = *this;      // copies only the pointers
    int rank = 1;
    while (!copy.isEmpty()) {       // take them out of the COPY one by one: most urgent first
        Incident* x = copy.extractMax();
        std::cout << "  " << paint(std::to_string(rank++) + ".", C_HEAP) << " incident " << x->id << " " << x->kind << "  severity " << x->severity
                  << ", " << x->affected << " people, priority " << x->priority << "\n";
    }
}
