# Emergency Vehicle Green Corridor System

A B.Tech CSE Data Structures & Algorithms project simulating an intelligent emergency traffic management and **Green Corridor** dispatch system. The core graph, pathfinding, priority scheduling, signal preemption, CSV persistence, and HTTP server are written entirely in modular **C11**, paired with a clean **HTML5 / CSS3 / minimal JavaScript** control-room dashboard.

---

## 1. Architecture Overview

```mermaid
flowchart LR
    UI["Frontend Dashboard (HTML5 + CSS3 + JS)"] <-->|"HTTP/1.1 + JSON REST API"| SRV["C HTTP Server (server.c / WinSock2)"]
    SRV --> EM["Emergency & Dispatch (emergency.c + priority_queue.c)"]
    SRV --> TS["Traffic Signal & Rerouting (traffic_signal.c)"]
    SRV --> FH["CSV & Report File I/O (file_handler.c)"]
    EM --> DJ["Fastest Route (dijkstra.c + minheap.c)"]
    SRV --> BFS["Alternate Routes (bfs.c + Manual Queue)"]
    DJ --> GR["City Graph (graph.c - Adjacency List)"]
    BFS --> GR
    TS --> GR
    FH <--> DATA["data/*.csv & reports/*.txt"]
```

---

## 2. Project Folder Structure

```text
Emergency-Green-Corridor/
├── backend/
│   ├── main.c              # Entry point (--test, --cli, and HTTP server modes)
│   ├── graph.h / graph.c   # Weighted Adjacency List graph + dynamic road status
│   ├── minheap.h / .c      # Indexed Binary Min Heap for Dijkstra's algorithm
│   ├── dijkstra.h / .c     # Fastest travel-time shortest path finder
│   ├── bfs.h / .c          # Manual Circular Queue + BFS min-edge & detour routes
│   ├── priority_queue.h/.c # Binary Max Heap with FIFO tie-breaking for urgency
│   ├── emergency.h / .c    # Hospital registry, vehicle validation & dispatch
│   ├── traffic_signal.h/.c # Signal state machine, green corridor lock & rerouting
│   ├── file_handler.h / .c # CSV persistence & Journey Report .txt exporter
│   └── server.c            # Lightweight WinSock2 HTTP/1.1 server & JSON API
├── frontend/
│   ├── index.html          # Responsive 6-section control dashboard
│   ├── style.css           # Clean white/navy/red/green stylesheet
│   └── script.js           # Live fetch integration & SVG city network map
├── data/
│   ├── roads.csv           # 30 bidirectional city roads with distances & times
│   ├── hospitals.csv       # 3 hospitals mapped to city intersections
│   ├── signals.csv         # 18 intersections (13 signalized) & map coordinates
│   └── emergency_history.csv # Persistent emergency requests & route logs
├── reports/                # Saved Journey Report text files
├── screenshots/            # Application UI screenshots
├── Makefile
└── README.md
```

---

## 3. Data Structures & Algorithms Implemented Manually

1. **Weighted Graph via Adjacency List (`graph.c`)**
   - Represents **18 city intersections** as vertices and **30 bidirectional roads** (60 directed edges) as linked-list `AdjNode` nodes storing `distance_km`, `travel_time_sec`, `road_id`, and `is_blocked`.
   - Synchronizes `Road.is_blocked` across both directions when roads are closed or reopened.
2. **Dijkstra's Algorithm + Indexed Min Heap (`dijkstra.c`, `minheap.c`)**
   - Computes the fastest available route based on `travel_time_sec`, skipping blocked roads.
   - Uses a manually built binary Min Heap with an auxiliary `pos[vertex]` array enabling $O(1)$ membership lookup and $O(\log V)$ `decrease_key`.
3. **Breadth-First Search + Manual Circular Queue (`bfs.c`)**
   - Uses a manual FIFO circular array queue (`front`, `rear`, `count`) to compute minimum-edge (fewest intersections) paths.
   - Discovers distinct alternate detour routes by running BFS while excluding individual segments of the primary route without mutating the graph.
4. **Emergency Request Max-Priority Queue (`priority_queue.c`, `emergency.c`)**
   - Manually built Binary Max Heap ordering emergencies by severity (`4 = CRITICAL`, `3 = HIGH`, `2 = MEDIUM`, `1 = LOW`).
   - Uses a monotonic arrival `sequence` counter so equal-priority emergencies dispatch in deterministic FIFO order.
5. **Green Corridor Signal Preemption & Dynamic Rerouting (`traffic_signal.c`)**
   - Reference-counted signal locking (`preemption_count`) keeps shared intersections `GREEN` across overlapping emergency corridors until all active vehicles clear them.
   - Compares normal traffic signal delays against zero-wait Green Corridor travel.
   - Blocking or unblocking any road automatically identifies affected active/unreachable requests, releases old signal locks, recomputes optimal routes, and re-locks the new corridor.
6. **File Handling & Persistence (`file_handler.c`)**
   - Parses and serializes CSV datasets (`signals.csv`, `roads.csv`, `hospitals.csv`, `emergency_history.csv`) across restarts and exports formatted Journey Reports to `reports/`.

---

## 4. Time & Space Complexity Analysis

Let $V$ be the number of intersections, $E$ the number of road edges, $N$ the number of pending emergency requests, $P \le V$ the number of intersections on a route, and $A$ the number of active vehicles affected by a road update.

| Module / Algorithm | Time Complexity | Space Complexity | Notes |
| :--- | :--- | :--- | :--- |
| Graph Adjacency List | $O(1)$ edge insert | $O(V + E)$ | Linked lists per vertex + road table |
| Indexed Min Heap (`insert`, `decrease_key`, `extract_min`) | $O(\log V)$ | $O(V)$ | `pos[]` array avoids duplicate entries |
| **Dijkstra's Algorithm** | $O((V + E) \log V)$ | $O(V)$ | Early exit once destination is finalized |
| **BFS Minimum-Edge Path** | $O(V + E)$ | $O(V)$ | Manual circular `Queue` + `visited[]` |
| **BFS Alternate Routes** | $O(P \cdot (V + E))$ | $O(V + M \cdot V)$ | Tests edge exclusions for up to $M$ alternates |
| **Priority Queue (`push` / `pop`)** | $O(\log N)$ | $O(N)$ | Binary Max Heap with FIFO sequence tie-break |
| **Green Corridor Activation / Deactivation** | $O(P)$ | $O(1)$ | Reference-counted signal preemption |
| **Dynamic Road Block & Reroute** | $O(V + E + A(V + E)\log V)$ | $O(V)$ | Syncs blockage + reroutes affected vehicles |

---

## 5. Compilation & Usage (Windows MinGW GCC)

### Prerequisites
- **GCC** (MinGW GCC 6.3.0+ on Windows)
- Optional: `mingw32-make`

### Compile
From the `Emergency-Green-Corridor/` directory:

```powershell
gcc -std=c11 -Wall -Wextra -pedantic -O2 backend/main.c backend/graph.c backend/minheap.c backend/dijkstra.c backend/bfs.c backend/priority_queue.c backend/emergency.c backend/traffic_signal.c backend/file_handler.c backend/server.c -o backend/green_corridor.exe -lws2_32
```

Or using `Makefile`:
```powershell
mingw32-make
```

### Run Web Dashboard (C Backend + HTML/CSS Frontend)
```powershell
.\backend\green_corridor.exe
```
Then open **http://127.0.0.1:8080** in your browser. (You can pass a custom port, e.g. `.\backend\green_corridor.exe 8090`.)

### Run Automated 10-Case Test Suite
```powershell
.\backend\green_corridor.exe --test
```

### Run Interactive Console CLI
```powershell
.\backend\green_corridor.exe --cli
```

---

## 6. REST API Endpoints (C Server)

| Method & Endpoint | Description |
| :--- | :--- |
| `GET /` | Serves `frontend/index.html` (plus `/style.css` and `/script.js`) |
| `GET /api/state` | Returns live dashboard stats, intersections, roads, hospitals, signals, PQ, and requests |
| `GET /api/route?src=&dest=` | Runs Dijkstra fastest route, Green Corridor simulation, BFS min-edge, and alternates |
| `POST /api/requests` | Registers an emergency vehicle into the Max-Priority Queue |
| `POST /api/dispatch` | Dispatches highest-priority pending vehicle and activates its Green Corridor |
| `POST /api/complete` | Completes an active journey and releases corridor traffic signals |
| `POST /api/roads/block` | Blocks a road and dynamically reroutes affected active vehicles |
| `POST /api/roads/unblock` | Unblocks a road and recovers/upgrades affected vehicles |
| `POST /api/signals/cycle` | Advances normal traffic signal states while keeping corridor signals locked `GREEN` |
| `POST /api/reports/save` | Exports a formatted Journey Report `.txt` file into `reports/` |
| `POST /api/reset` | Restores all roads open and clears requests to baseline |

---

## 7. Verification Test Cases

All 10 required test cases are automated via `--test`:
1. Normal emergency route calculation (Dijkstra).
2. No route available (isolated destination handling).
3. Road blocked mid-journey (automatic detour + signal handoff).
4. Alternative route calculation (BFS minimum-edge & detour routes).
5. Multiple emergency requests queued concurrently.
6. Different emergency priorities with deterministic FIFO tie-breaking.
7. Invalid source or destination validation.
8. Multiple routes with different travel times vs hop counts (`4 -> 12`).
9. Green corridor activation, signal lock, and deactivation.
10. Full CSV data persistence across simulated program restarts.
