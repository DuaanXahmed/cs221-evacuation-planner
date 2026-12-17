// eventlog.cpp - singly linked list of events (Ayesha)
// Each event is a node made with new; nodes are joined by their `next` pointers.
#include "eventlog.h"
#include <iostream>
#include "color.h"

EventLog::EventLog() : head(nullptr), tail(nullptr), count(0), nextId(1) {}   // empty list, first id is 1

// Destructor: walk the chain and delete every node (save `next` BEFORE deleting the node).
EventLog::~EventLog() {
    EventNode* p = head;
    while (p != nullptr) {                 // free every node
        EventNode* next = p->next;
        delete p;
        p = next;
    }
}

// Add a new event at the end of the list. Returns its id.
int EventLog::add(int time, const std::string& text) {
    EventNode* node = new EventNode{nextId++, time, text, nullptr};
    if (head == nullptr) {                 // first event
        head = node;
        tail = node;
    } else {                               // append after the tail: O(1)
        tail->next = node;
        tail = node;
    }
    count++;
    return node->id;
}

// Find the event with this id and change its text. False if no such event.
bool EventLog::update(int id, const std::string& newText) {
    for (EventNode* p = head; p != nullptr; p = p->next) {   // walk from head to the end
        if (p->id == id) {
            p->text = newText;
            return true;
        }
    }
    return false;
}

// Delete the event with this id. We need the node BEFORE it (prev) to re-link the chain:
//   prev -> p -> next   becomes   prev -> next
bool EventLog::remove(int id) {
    EventNode* prev = nullptr;
    EventNode* p = head;
    while (p != nullptr && p->id != id) {  // find the node and the one before it
        prev = p;
        p = p->next;
    }
    if (p == nullptr) return false;        // not found
    if (prev == nullptr) head = p->next;   // removing the first node
    else prev->next = p->next;
    if (p == tail) tail = prev;            // removing the last node
    delete p;
    count--;
    return true;
}

// Print every event, oldest first.
void EventLog::print() const {
    TextColour tc(C_LOG);   // output of this function is in the log colour
    if (head == nullptr) {
        std::cout << "  (no events)\n";
        return;
    }
    for (EventNode* p = head; p != nullptr; p = p->next)
        std::cout << "  " << paint("#" + std::to_string(p->id) + "  [t=" + std::to_string(p->time) + "]", C_LOG) << "  " << p->text << "\n";
}

int EventLog::size() const { return count; }
