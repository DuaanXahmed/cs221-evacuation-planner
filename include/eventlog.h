// eventlog.h - singly linked list of events (Ayesha)
// Every change made while the program runs is added here (insert at the tail).
//
// WHAT A SINGLY LINKED LIST IS:
//   A chain of nodes. Each node holds one event and a pointer (next) to the node after it.
//   head = first node, tail = last node, the last node's next is nullptr (end of the chain).
//   head -> [#1 Loaded] -> [#2 Road J4-J8 BLOCKED] -> [#3 ...] -> nullptr
//   Keeping a tail pointer makes adding at the end O(1): no need to walk the whole chain.
#ifndef EVENTLOG_H
#define EVENTLOG_H

#include <string>

struct EventNode {
    int id;                  // event number shown to the user (#1, #2, ...)
    int time;                // value of campus.clock when it happened
    std::string text;        // e.g. "Road J4-J8 BLOCKED"
    EventNode* next;         // the next event, or nullptr if this is the last one
};

class EventLog {
private:
    EventNode* head;
    EventNode* tail;
    int count;               // number of events in the list
    int nextId;              // id the next new event gets (ids are never reused)

public:
    EventLog();
    ~EventLog();                                     // frees every node
    EventLog(const EventLog&) = delete;              // owns its nodes: no copies
    EventLog& operator=(const EventLog&) = delete;

    int  add(int time, const std::string& text);    // insert at tail, returns event id       O(1)
    bool update(int id, const std::string& newText); // change the text of one event           O(n)
    bool remove(int id);                             // delete one event                        O(n)
    void print() const;                              // traverse from head to tail              O(n)
    int  size() const;
};

#endif
