// eventlog.h - singly linked list of events (Ayesha)
// Every change made while the program runs is added here (insert at the tail).
#ifndef EVENTLOG_H
#define EVENTLOG_H

#include <string>

struct EventNode {
    int id;
    int time;
    std::string text;        // e.g. "Road J4-J8 BLOCKED"
    EventNode* next;
};

class EventLog {
private:
    EventNode* head;
    EventNode* tail;
    int count;
    int nextId;

public:
    EventLog();
    ~EventLog();
    EventLog(const EventLog&) = delete;              // owns its nodes: no copies
    EventLog& operator=(const EventLog&) = delete;

    int  add(int time, const std::string& text);    // insert at tail, returns event id       O(1)
    bool update(int id, const std::string& newText); // change the text of one event           O(n)
    bool remove(int id);                             // delete one event                        O(n)
    void print() const;                              // traverse from head to tail              O(n)
    int  size() const;
};

#endif
