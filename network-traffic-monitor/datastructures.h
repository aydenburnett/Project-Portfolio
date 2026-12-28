#ifndef DATASTRUCTURES_H
#define DATASTRUCTURES_H

#include <string>

// Event model shared by the queue, hash table, tree, heap, and monitor
enum class EventType { CONNECT, DENIED, DATA };

struct TrafficEvent {
    int timestamp;
    std::string sourceIp;
    int destinationPort;
    int bytes;
    EventType type;
};

const char* typeName(EventType type);
void printEvent(const TrafficEvent& event);

// Circular array queue: FIFO enqueue/dequeue are O(1)
class EventQueue {
private:
    enum { CAPACITY = 256 };
    TrafficEvent items[CAPACITY];
    int frontIndex;
    int itemCount;

public:
    EventQueue();
    bool enqueue(const TrafficEvent& event);
    bool dequeue(TrafficEvent& result);
    int size() const;
    bool isEmpty() const;
    void display() const;
};

struct IpStats {
    bool occupied;
    std::string ip;
    int eventCount;
    int deniedCount;
    long long totalBytes;

    IpStats();
};

// Open-addressed hash table with linear probing
class IpHashTable {
private:
    enum { CAPACITY = 257 };
    IpStats slots[CAPACITY];
    int distinctIpCount;
    unsigned long hashIp(const std::string& ip) const;

public:
    IpHashTable();
    bool record(const TrafficEvent& event);
    const IpStats* find(const std::string& ip) const;
    void displayAll() const;
};

struct TreeNode;

// Unbalanced BST keyed by event timestamp
class EventBST {
private:
    TreeNode* root;
    int nodeCount;
    TreeNode* insertNode(TreeNode* node, const TrafficEvent& event);
    void printRange(TreeNode* node, int first, int last, int& printed) const;
    void destroy(TreeNode* node);

public:
    EventBST();
    ~EventBST();
    EventBST(const EventBST&) = delete;
    EventBST& operator=(const EventBST&) = delete;
    void insert(const TrafficEvent& event);
    int size() const;
    void showRange(int first, int last) const;
};

struct Alert {
    int priority;
    int timestamp;
    std::string sourceIp;
    std::string reason;
};

bool higherPriority(const Alert& a, const Alert& b);
void printAlert(const Alert& alert);

// Array max heap: peek O(1) | push/pop O(log n)
class AlertMaxHeap {
private:
    enum { CAPACITY = 256 };
    Alert items[CAPACITY];
    int itemCount;
    void swapItems(int a, int b);

public:
    AlertMaxHeap();
    int size() const;
    bool isEmpty() const;
    bool push(const Alert& alert);
    bool peek(Alert& result) const;
    bool pop(Alert& result);
};

#endif // DATASTRUCTURES_H
