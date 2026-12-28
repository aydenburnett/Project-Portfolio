#ifndef NETWORKMONITOR_H
#define NETWORKMONITOR_H

#include "datastructures.h"

class NetworkMonitor {
private:
    EventQueue incoming;
    IpHashTable ipStats;
    EventBST eventIndex;
    AlertMaxHeap alerts;
    int nextTimestamp;

    bool enqueueEvent(EventType type, const std::string& ip, int port, int bytes);
    void processOne();
    void addManualEvent();
    void loadSampleTraffic();
    void showIpDetails() const;
    void showHighestAlert(bool removeAfterDisplay);
    void explainStructures() const;

public:
    NetworkMonitor();
    void run();
};

#endif // NETWORKMONITOR_H
