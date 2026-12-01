# Emergency Vehicle Green Corridor System

**Course:** B.Tech Computer Science & Engineering — Data Structures & Algorithms  
**Technology Stack:** C (C11), Data Structures & Algorithms, WinSock2 HTTP Server, HTML5, CSS3, JavaScript, CSV File Handling

---

## 1. Abstract & Problem Statement

In dense urban road networks, emergency vehicles such as ambulances and fire trucks lose critical response time waiting at red traffic signals and encountering unexpected road closures. The **Emergency Vehicle Green Corridor System** simulates a real-time municipal traffic control center that:
1. Models the city road network as a weighted adjacency-list graph.
2. Computes the fastest available route using **Dijkstra's Algorithm** backed by a manually implemented **Indexed Binary Min Heap**.
3. Explores minimum-edge and alternate detour routes using **Breadth-First Search (BFS)** with a manually implemented **Circular FIFO Queue**.
4. Prioritizes simultaneous emergency requests using a **Binary Max-Heap Priority Queue** with deterministic FIFO tie-breaking.
5. Preempts traffic signals along active routes to create **Green Corridors** and quantifies waiting time saved compared to normal traffic.
6. Dynamically blocks/unblocks roads and automatically recalculates affected active corridors.
7. Persists city state and exports formatted **Journey Reports** using C file handling.

---

## 2. System Architecture & Module Breakdown

| Module | File(s) | Purpose |
| :--- | :--- | :--- |
| Graph Engine | `backend/graph.h`, `backend/graph.c` | Weighted Adjacency List (`AdjNode`) + `Road` & `Intersection` tables; supports dynamic blockage synchronization across two-way roads. |
| Indexed Min Heap | `backend/minheap.h`, `backend/minheap.c` | Array-based Min Heap with `pos[vertex]` index map supporting $O(\log V)$ `decrease_key` and $O(1)$ membership lookup. |
| Shortest-Time Router | `backend/dijkstra.h`, `backend/dijkstra.c` | Dijkstra's algorithm minimizing `travel_time_sec` over open roads, reconstructing path intersections, road IDs, distance, and signal counts. |
| Alternate Route Explorer | `backend/bfs.h`, `backend/bfs.c` | Manual circular array Queue + BFS minimum-edge pathfinding + non-mutating edge-exclusion alternate route discovery. |
| Urgency Priority Queue | `backend/priority_queue.h`, `backend/priority_queue.c` | Binary Max Heap prioritizing `CRITICAL (4)` down to `LOW (1)` with monotonic `sequence` tie-breaking. |
| Emergency & Hospital Manager | `backend/emergency.h`, `backend/emergency.c` | Hospital registry, vehicle input validation, request lifecycle (`PENDING -> ACTIVE -> COMPLETED / UNREACHABLE`). |
| Traffic Signal & Rerouting | `backend/traffic_signal.h`, `backend/traffic_signal.c` | Signal cycle state machine (`RED -> GREEN -> YELLOW -> RED`), reference-counted Green Corridor locking, and dynamic rerouting on road updates. |
| Persistence & Reports | `backend/file_handler.h`, `backend/file_handler.c` | CSV dataset load/save (`signals.csv`, `roads.csv`, `hospitals.csv`, `emergency_history.csv`) and Journey Report `.txt` generation. |
| HTTP Server | `backend/server.c` | Pure C WinSock2 HTTP/1.1 server serving static HTML/CSS/JS assets and JSON REST endpoints. |
| Frontend Dashboard | `frontend/index.html`, `style.css`, `script.js` | Six-section responsive control room UI with live SVG network map and C-backed statistics. |

---

## 3. City Network Dataset

- **18 Intersections** (`ID 0`–`17`) with 2D coordinates for visual mapping.
- **30 Bidirectional Roads** (`ID 1`–`30`, 60 directed adjacency edges) ranging from `1.00 km` (`75s`) to `2.30 km` (`165s`), including intentional hop-count vs travel-time tradeoffs (e.g., `4 -> 12`: 4 hops in `440s` via Riverfront Drive vs 3 hops in `465s` via East Stadium Road).
- **13 Traffic Signals** distributed across major junctions.
- **3 Hospitals**:
  - `H1`: City General Hospital (Intersection `5`, 420 beds)
  - `H2`: St. Jude Trauma Center (Intersection `12`, 310 beds)
  - `H3`: Metro Heart Institute (Intersection `17`, 250 beds)

---

## 4. Time & Space Complexity Summary

- **Graph Storage:** $O(V + E)$ space.
- **Dijkstra's Algorithm (Indexed Min Heap):** $O((V + E) \log V)$ time, $O(V)$ auxiliary space.
- **BFS Minimum-Edge Path:** $O(V + E)$ time, $O(V)$ space.
- **BFS Alternate Routes:** $O(P \cdot (V + E))$ time where $P \le V$ is the primary route's hop count.
- **Emergency Priority Queue:** $O(\log N)$ push/pop, $O(1)$ peek, $O(N)$ space.
- **Dynamic Road Blockage & Rerouting:** $O(V + E + A(V + E) \log V)$ where $A$ is the number of active vehicles using the blocked road.

---

## 5. Verification Results (10 / 10 Automated Tests Passed)

Executed `backend/green_corridor.exe --test`:

1. **Normal emergency route (`0 -> 5`)**: PASS (`235s`, `2.90 km`).
2. **No route available (isolated node `12`)**: PASS (gracefully reports unreachable).
3. **Road blocked mid-journey (`#17` blocked)**: PASS (automatically rerouted `440s -> 465s`, `reroute_count = 1`).
4. **Alternative route calculation (`0 -> 5`)**: PASS (found `2` distinct BFS alternate routes).
5. **Multiple emergency requests**: PASS (`3` concurrent requests queued).
6. **Priority & FIFO tie-breaking**: PASS (`CRITICAL` dispatched before `HIGH`; earlier `AMB-M1` dispatched before `AMB-M2`).
7. **Invalid source/destination rejection**: PASS (invalid IDs `-1` and `99` rejected).
8. **Travel-time vs hop tradeoff (`4 -> 12`)**: PASS (Dijkstra selected `440s` / 5 nodes; BFS selected `465s` / 4 nodes).
9. **Green corridor activation & deactivation**: PASS (`148s` saved while active; signals cleanly released on completion).
10. **Data persistence after restart**: PASS (blocked road `#14` and active request `AMB-PERSIST` restored across fresh reload).

