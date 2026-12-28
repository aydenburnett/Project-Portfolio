# Network Traffic Monitor Simulator

A C++ command-line simulator that processes synthetic network events and ranks alerts by severity. I built it to show how four data structures work together to stage traffic, track activity by source, search event history, and triage alerts. It does not capture live packets or block connections.

## Build and run

From the root of this repository, with a C++ compiler available:

```sh
cd network-traffic-monitor
g++ -std=c++11 -Wall -Wextra -pedantic main.cpp datastructures.cpp networkmonitor.cpp -o network-monitor
./network-monitor
```

## How it works

```mermaid
flowchart LR
    A[Sample or manual events] --> B[FIFO circular queue]
    B --> C[Process next event]
    C --> D[BST: timestamp history]
    C --> E[Hash table: source counters]
    C --> F[Alert rules]
    E --> F
    F -->|Rule matched| G[Max heap: alerts]
    G --> H[View or remove highest priority]
```

The monitor assigns each accepted event a sequential timestamp (an event ID, not wall-clock time). When it processes an event, it adds that event to the history, updates source statistics, and checks two rules:

- **Repeated denials:** The fourth denied event from a source generates an alert at priority 60. Each subsequent denial adds 5 to that source's new alert priority, capped at 100. Counts are cumulative, not limited to a time window.
- **Large transfer:** An event with at least 100,000 bytes generates a priority-70 alert if it did not already trigger the repeated-denial rule.

### Data structures

| Structure | Role | Operation costs |
| --- | --- | --- |
| Circular array queue | Stages up to 256 pending events in arrival order | Enqueue/dequeue: O(1) |
| Linear-probing hash table | Tracks event, denial, and byte totals for up to 257 distinct sources | Lookup/update: O(1) on average at a reasonable load; worst case probes the whole table |
| Unbalanced binary search tree | Indexes processed events by timestamp and supports inclusive range queries | Insert: O(h); range query: O(h + k), where h is tree height and k is the number of results |
| Array-backed max heap | Stores up to 256 alerts; highest priority first, with earlier timestamps breaking ties | Peek: O(1); push/pop: O(log a) for a queued alerts |

## Try the sample traffic

1. Choose **2** to queue eight sample events, then **4** to process them.
2. Choose **9** to see the priority-70 alert from the 180,000-byte transfer. Choose **10** to remove it, then **9** again to see the priority-60 alert from the fourth denial.
3. Choose **7** and enter `203.0.113.77` to see four denied events and zero bytes for that source.
4. Choose **8** and enter **5** and **7** to see the three events in that inclusive range. Choose **0** to exit.

## Project layout

```text
network-traffic-monitor/
├── README.md             # Build, design, and demo walkthrough
├── README.txt            # Original project notes
├── main.cpp              # Program entry point
├── networkmonitor.h      # Monitor interface
├── networkmonitor.cpp    # Menu, sample events, processing, and alert rules
├── datastructures.h      # Models and data structure interfaces
└── datastructures.cpp    # Queue, hash table, BST, and heap implementations
```

## Limits and next steps

When the queue is full, the simulator rejects new events, prints a message, and keeps already-queued events intact. A rejected event does not consume an event ID. If the alert heap is full, the event is still processed, but its alert is not queued.

Because processed timestamps increase monotonically, the unbalanced BST can become a chain. A balanced tree would keep the history index efficient as the event count grows. A rolling window for denied connections would also distinguish a burst from denials spread across a long session.
