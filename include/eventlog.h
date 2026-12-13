// eventlog.h - singly linked list of events (Ayesha)
#ifndef EVENTLOG_H
#define EVENTLOG_H

#include <string>

struct EventNode {
    int id;
    int time;
    std::string text;        // e.g. "Road L05-L09 BLOCKED"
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

    int  add(int time, const std::string& text);        // returns event id
    bool update(int id, const std::string& newText);
    bool remove(int id);
    void print() const;                                  // traverse
    int  size() const;
};

#endif
