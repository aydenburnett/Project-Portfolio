#include "networkmonitor.h"

#include <iostream>
#include <limits>
#include <string>

namespace {

// Reads bounded integer input and retries after invalid or out-of-range input
int readInt(const std::string& prompt, int minimum, int maximum) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= minimum && value <= maximum) return value;
        std::cout << "Enter a whole number from " << minimum << " to " << maximum << ".\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

// Keep asking until the source label/IP is non-empty
std::string readIp(const std::string& prompt) {
    std::string ip;
    while (true) {
        std::cout << prompt;
        if (std::cin >> ip && !ip.empty()) return ip;
        std::cout << "Enter a non-empty source label or IP address.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

} // namespace

NetworkMonitor::NetworkMonitor() : nextTimestamp(1) {}

// Assigns next timestamp and queues event; a full queue does not consume the ID
bool NetworkMonitor::enqueueEvent(EventType type, const std::string& ip, int port, int bytes) {
    TrafficEvent event = {nextTimestamp, ip, port, bytes, type};
    if (!incoming.enqueue(event)) {
        std::cout << "Queue is full; event was not added.\n";
        return false;
    }
    ++nextTimestamp;
    return true;
}

// Removes one queued event, indexes it, updates its source counters, and checks alert rules
void NetworkMonitor::processOne() {
    TrafficEvent event;
    if (!incoming.dequeue(event)) {
        std::cout << "No pending event to process.\n";
        return;
    }

    eventIndex.insert(event);
    bool statsSaved = ipStats.record(event);
    std::cout << "Processed: ";
    printEvent(event);
    if (!statsSaved) std::cout << "Warning: IP statistics table is full.\n";

    Alert alert;
    bool shouldAlert = false;
    // Four or more denials from same source trigger an alert with rising priority
if (event.type == EventType::DENIED) {
        const IpStats* stats = ipStats.find(event.sourceIp);
        if (stats != nullptr && stats->deniedCount >= 4) {
            alert.priority = 60 + (stats->deniedCount - 4) * 5;
            if (alert.priority > 100) alert.priority = 100;
            alert.timestamp = event.timestamp;
            alert.sourceIp = event.sourceIp;
            alert.reason = "repeated denied connection attempts (" +
                           std::to_string(stats->deniedCount) + " total)";
            shouldAlert = true;
        }
    }
    // A single very large transfer also creates an alert
if (!shouldAlert && event.bytes >= 100000) {
        alert.priority = 70;
        alert.timestamp = event.timestamp;
        alert.sourceIp = event.sourceIp;
        alert.reason = "single event transferred at least 100000 bytes";
        shouldAlert = true;
    }
    if (shouldAlert) {
        if (alerts.push(alert)) {
            std::cout << "ALERT queued: ";
            printAlert(alert);
        } else {
            std::cout << "Alert heap is full; alert could not be queued.\n";
        }
    }
}

// Collects one user-defined event and checks its type, port, and byte count
void NetworkMonitor::addManualEvent() {
    std::cout << "Event type: 1=CONNECT, 2=DENIED, 3=DATA\n";
    int choice = readInt("Type: ", 1, 3);
    EventType type = choice == 1 ? EventType::CONNECT :
                     choice == 2 ? EventType::DENIED : EventType::DATA;
    std::string ip = readIp("Source IP/label: ");
    int port = readInt("Destination port (1-65535): ", 1, 65535);
    int bytes = readInt("Bytes transferred (0-10000000): ", 0, 10000000);
    if (enqueueEvent(type, ip, port, bytes))
        std::cout << "Event added to the incoming queue.\n";
}

// Queues a mix of suspicious events
void NetworkMonitor::loadSampleTraffic() {
    struct Sample { EventType type; const char* ip; int port; int bytes; };
    const Sample samples[] = {
        {EventType::CONNECT, "198.51.100.10", 443, 500},
        {EventType::DENIED,  "203.0.113.77", 22, 0},
        {EventType::CONNECT, "192.0.2.44", 80, 900},
        {EventType::DENIED,  "203.0.113.77", 22, 0},
        {EventType::DATA,    "198.51.100.10", 443, 180000},
        {EventType::DENIED,  "203.0.113.77", 22, 0},
        {EventType::DENIED,  "203.0.113.77", 22, 0},
        {EventType::CONNECT, "192.0.2.44", 80, 700}
    };
    int added = 0;
    int count = static_cast<int>(sizeof(samples) / sizeof(samples[0]));
    for (int i = 0; i < count; ++i) {
        if (enqueueEvent(samples[i].type, samples[i].ip,
                         samples[i].port, samples[i].bytes)) ++added;
        else break;
    }
    std::cout << added << " sample events added to the queue.\n";
}

// Queries source hash table and reports either its counters or a not-found result
void NetworkMonitor::showIpDetails() const {
    std::string ip = readIp("IP/label to look up: ");
    const IpStats* stats = ipStats.find(ip);
    if (stats == nullptr) {
        std::cout << "No processed events found for " << ip << ".\n";
        return;
    }
    std::cout << ip << " | events=" << stats->eventCount
              << " | denied=" << stats->deniedCount
              << " | bytes=" << stats->totalBytes << '\n';
}

// Peeks at heap root, or removes that highest-priority alert when requested
void NetworkMonitor::showHighestAlert(bool removeAfterDisplay) {
    Alert alert;
    if (removeAfterDisplay ? !alerts.pop(alert) : !alerts.peek(alert)) {
        std::cout << "There are no pending alerts.\n";
        return;
    }
    std::cout << (removeAfterDisplay ? "Removed highest-priority alert: " :
                                       "Highest-priority alert: ");
    printAlert(alert);
}

// Prints each structure’s project role, expected operation costs, and current counts
void NetworkMonitor::explainStructures() const {
    std::cout << "\nData structures and expected costs\n"
              << "  Circular queue: arrival staging, FIFO enqueue/dequeue O(1).\n"
              << "    A linked queue can grow dynamically, but the fixed array makes\n"
              << "    wraparound behavior visible, with a capacity of 256.\n"
              << "  Open-addressed hash table: per-IP counters, average lookup/update O(1),\n"
              << "    worst case O(257) due to collisions. It is faster on average than\n"
              << "    scanning every event. This fixed table has no deletion.\n"
              << "  Unbalanced BST: timestamp index and range retrieval O(h + k) in a\n"
              << "    balanced shape, O(n) worst case. It keeps events ordered without\n"
              << "    sorting the entire log for each range query.\n"
              << "  Max heap: alert triage, peek O(1), insert/remove O(log a). It gives\n"
              << "    immediate access to the most urgent alert without sorting all alerts.\n"
              << "\nCounts now: queued=" << incoming.size()
              << ", processed=" << eventIndex.size()
              << ", alerts=" << alerts.size() << ".\n";
}

// Keeps the menu active and routes each validated choice
void NetworkMonitor::run() {
    bool running = true;
    while (running) {
        std::cout << "\n=== Network Traffic Monitor ===\n"
                  << "1. Add one simulated event\n"
                  << "2. Load sample traffic\n"
                  << "3. Process next event\n"
                  << "4. Process all queued events\n"
                  << "5. Show pending queue\n"
                  << "6. Show statistics for all source IPs\n"
                  << "7. Look up one source IP\n"
                  << "8. Search processed events by timestamp range\n"
                  << "9. View highest-priority alert\n"
                  << "10. Remove highest-priority alert\n"
                  << "11. Data structures and complexity\n"
                  << "0. Exit\n";
        int choice = readInt("Select: ", 0, 11);
        switch (choice) {
            case 1: addManualEvent(); break;
            case 2: loadSampleTraffic(); break;
            case 3: processOne(); break;
            case 4:
                if (incoming.isEmpty()) std::cout << "No pending events to process.\n";
                while (!incoming.isEmpty()) processOne();
                break;
            case 5: incoming.display(); break;
            case 6: ipStats.displayAll(); break;
            case 7: showIpDetails(); break;
            case 8: {
                int first = readInt("First timestamp (0 or greater): ", 0, 1000000000);
                int last = readInt("Last timestamp (0 or greater): ", 0, 1000000000);
                std::cout << "Processed events in timestamp range " << first << ".." << last << ":\n";
                eventIndex.showRange(first, last);
                break;
            }
            case 9: showHighestAlert(false); break;
            case 10: showHighestAlert(true); break;
            case 11: explainStructures(); break;
            case 0: running = false; break;
        }
    }
    std::cout << "Monitor closed.\n";
}
