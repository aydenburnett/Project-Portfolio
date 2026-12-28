#include "datastructures.h"

#include <iostream>

// Converts the event enum to readable label used in console output
const char* typeName(EventType type) {
    switch (type) {
        case EventType::CONNECT: return "CONNECT";
        case EventType::DENIED:  return "DENIED";
        case EventType::DATA:    return "DATA";
    }
    return "UNKNOWN";
}

void printEvent(const TrafficEvent& event) {
    std::cout << "#" << event.timestamp << "  " << typeName(event.type)
              << "  source=" << event.sourceIp
              << "  port=" << event.destinationPort
              << "  bytes=" << event.bytes << '\n';
}

// Circular queue

EventQueue::EventQueue() : frontIndex(0), itemCount(0) {}

// Adds at ring-buffer tail and wraps that index with modulo capacity
bool EventQueue::enqueue(const TrafficEvent& event) {
    if (itemCount == CAPACITY) return false;
    int backIndex = (frontIndex + itemCount) % CAPACITY;
    items[backIndex] = event;
    ++itemCount;
    return true;
}

// Removes oldest event, advances front index with wraparound, and decreases count
bool EventQueue::dequeue(TrafficEvent& result) {
    if (itemCount == 0) return false;
    result = items[frontIndex];
    frontIndex = (frontIndex + 1) % CAPACITY;
    --itemCount;
    return true;
}

int EventQueue::size() const { return itemCount; }
bool EventQueue::isEmpty() const { return itemCount == 0; }

void EventQueue::display() const {
    if (isEmpty()) {
        std::cout << "The incoming-event queue is empty.\n";
        return;
    }
    std::cout << "Pending events (oldest first):\n";
    for (int i = 0; i < itemCount; ++i) {
        int index = (frontIndex + i) % CAPACITY;
        printEvent(items[index]);
    }
}

// Open-addressed hash table

IpStats::IpStats()
    : occupied(false), eventCount(0), deniedCount(0), totalBytes(0) {}

IpHashTable::IpHashTable() : distinctIpCount(0) {}

unsigned long IpHashTable::hashIp(const std::string& ip) const {
    unsigned long hash = 5381;
    for (std::size_t i = 0; i < ip.length(); ++i) {
        hash = ((hash << 5) + hash) + static_cast<unsigned char>(ip[i]);
    }
    return hash % CAPACITY;
}

// Probes from IP hash until it finds existing slot or a free slot to initialize
bool IpHashTable::record(const TrafficEvent& event) {
    int start = static_cast<int>(hashIp(event.sourceIp));
    for (int step = 0; step < CAPACITY; ++step) {
        int index = (start + step) % CAPACITY;
        if (!slots[index].occupied) {
            slots[index].occupied = true;
            slots[index].ip = event.sourceIp;
            slots[index].eventCount = 0;
            slots[index].deniedCount = 0;
            slots[index].totalBytes = 0;
            ++distinctIpCount;
        }
        if (slots[index].ip == event.sourceIp) {
            ++slots[index].eventCount;
            if (event.type == EventType::DENIED) ++slots[index].deniedCount;
            slots[index].totalBytes += event.bytes;
            return true;
        }
    }
    return false;
}

// Starts at IP’s hash slot and stops at a matching address or first empty slot
const IpStats* IpHashTable::find(const std::string& ip) const {
    int start = static_cast<int>(hashIp(ip));
    for (int step = 0; step < CAPACITY; ++step) {
        int index = (start + step) % CAPACITY;
        if (!slots[index].occupied) return nullptr;
        if (slots[index].ip == ip) return &slots[index];
    }
    return nullptr;
}

void IpHashTable::displayAll() const {
    if (distinctIpCount == 0) {
        std::cout << "No processed source addresses yet.\n";
        return;
    }
    std::cout << "Source statistics (table order):\n";
    for (int i = 0; i < CAPACITY; ++i) {
        if (slots[i].occupied) {
            std::cout << "  " << slots[i].ip
                      << " | events=" << slots[i].eventCount
                      << " | denied=" << slots[i].deniedCount
                      << " | bytes=" << slots[i].totalBytes << '\n';
        }
    }
}

// Timestamp BST

struct TreeNode {
    TrafficEvent event;
    TreeNode* left;
    TreeNode* right;
    explicit TreeNode(const TrafficEvent& value)
        : event(value), left(nullptr), right(nullptr) {}
};

EventBST::EventBST() : root(nullptr), nodeCount(0) {}
EventBST::~EventBST() { destroy(root); }

// Recursively follows timestamp ordering until it finds insertion point
TreeNode* EventBST::insertNode(TreeNode* node, const TrafficEvent& event) {
    if (node == nullptr) return new TreeNode(event);
    if (event.timestamp < node->event.timestamp)
        node->left = insertNode(node->left, event);
    else if (event.timestamp > node->event.timestamp)
        node->right = insertNode(node->right, event);
    return node; // timestamps are unique meaning ignore duplicates
}

void EventBST::insert(const TrafficEvent& event) {
    root = insertNode(root, event);
    ++nodeCount;
}

int EventBST::size() const { return nodeCount; }

// Visits matching events in timestamp order and prunes branches outside range
void EventBST::printRange(TreeNode* node, int first, int last, int& printed) const {
    if (node == nullptr) return;
    if (node->event.timestamp > first)
        printRange(node->left, first, last, printed);
    if (node->event.timestamp >= first && node->event.timestamp <= last) {
        printEvent(node->event);
        ++printed;
    }
    if (node->event.timestamp < last)
        printRange(node->right, first, last, printed);
}

// Deletes tree recursively so all dynamically allocated nodes are released
void EventBST::destroy(TreeNode* node) {
    if (node == nullptr) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void EventBST::showRange(int first, int last) const {
    if (first > last) {
        std::cout << "Start timestamp must be less than or equal to end.\n";
        return;
    }
    int printed = 0;
    printRange(root, first, last, printed);
    if (printed == 0) std::cout << "No processed events in that range.\n";
}

// Max heap

bool higherPriority(const Alert& a, const Alert& b) {
    if (a.priority != b.priority) return a.priority > b.priority;
    return a.timestamp < b.timestamp; // earlier event wins a tie
}

void printAlert(const Alert& alert) {
    std::cout << "Priority " << alert.priority << " | event #" << alert.timestamp
              << " | source=" << alert.sourceIp << " | " << alert.reason << '\n';
}

AlertMaxHeap::AlertMaxHeap() : itemCount(0) {}
int AlertMaxHeap::size() const { return itemCount; }
bool AlertMaxHeap::isEmpty() const { return itemCount == 0; }

void AlertMaxHeap::swapItems(int a, int b) {
    Alert temp = items[a];
    items[a] = items[b];
    items[b] = temp;
}

// Places a new alert in a leaf and sifts it upward to restore max-heap order
bool AlertMaxHeap::push(const Alert& alert) {
    if (itemCount == CAPACITY) return false;
    int index = itemCount++;
    items[index] = alert;
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (!higherPriority(items[index], items[parent])) break;
        swapItems(index, parent);
        index = parent;
    }
    return true;
}

bool AlertMaxHeap::peek(Alert& result) const {
    if (isEmpty()) return false;
    result = items[0];
    return true;
}

// Removes highest-priority alert, moves last entry to the root, then sifts down
bool AlertMaxHeap::pop(Alert& result) {
    if (isEmpty()) return false;
    result = items[0];
    --itemCount;
    if (itemCount == 0) return true;
    items[0] = items[itemCount];
    int index = 0;
    while (true) {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int best = index;
        if (left < itemCount && higherPriority(items[left], items[best])) best = left;
        if (right < itemCount && higherPriority(items[right], items[best])) best = right;
        if (best == index) break;
        swapItems(index, best);
        index = best;
    }
    return true;
}
