<!--
  Panipat Institute of Engineering & Technology (PIET)
  B.Tech Computer Science & Engineering - Training / Project Report
  Project: Emergency Vehicle Green Corridor System
  Formatting Guide:
    - Paper: A4 Executive Bond | Margins: Left 1.5", Top/Right/Bottom 1.0"
    - Body: Times New Roman, 12 pt, 1.5 line spacing, Justified, 6 pt before/after
    - Paragraph Heading: Times New Roman, 14 pt, Underlined, Left Aligned
    - Chapter Heading: Times New Roman, 16 pt, Centered, 12 pt before/after
    - Code Listings: Courier New, 10 pt
    - Front Matter Page Numbers: Lower-case Roman (i, ii, iii, ...)
    - Chapter Page Numbers: Natural Numbers (1, 2, 3, ...) centered at bottom
-->

# Emergency Vehicle Green Corridor System

<div align="center">

**Training / Project Report**  
*on*  
**Emergency Vehicle Green Corridor System**

*Submitted in partial fulfillment of the requirements for the award of the degree of*  
**Bachelor of Technology**  
*in*  
**Computer Science & Engineering**

**Submitted By:**  
`<Student Name>`  
Roll No.: `<Roll No.>`  
Batch: `<Batch, e.g., 2023–2027>`

**Panipat Institute of Engineering & Technology (PIET)**  
*(Affiliated to Kurukshetra University, Kurukshetra, India)*  
Samalkha, Panipat  
Session: `<Session, e.g., 2026–2027>`

</div>

---

## CANDIDATE'S DECLARATION *(Page i)*

I hereby declare that the work presented in this training/project report entitled **"Emergency Vehicle Green Corridor System"**, submitted in partial fulfillment of the requirement for the award of the degree of **Bachelor of Technology in Computer Science & Engineering**, submitted to **Panipat Institute of Engineering & Technology, Kurukshetra University, Kurukshetra, India** is an authentic record of my own work carried out during the period from `<From Date>` to `<To Date>` under the guidance of `<Mentor Name With Designation>`.

The work reported in this project report has not been submitted by me for the award of any other degree or diploma.

Date: `<Date>`  
Place: Samalkha, Panipat  

`<Student Name>`  
Roll No.: `<Roll No.>`

---

## CERTIFICATE *(Page ii)*

This is to certify that the training/project report (Code: `<Course/Training Code, e.g., CSE-408>`) entitled **"Emergency Vehicle Green Corridor System"** done by **`<Student Name>`**, Roll No. **`<Roll No.>`**, is an authentic work carried out by him/her at **`<Company / Institute Name>`** under my guidance. The matter embodied in this project work has not been submitted earlier for the award of any degree or diploma to the best of my knowledge and belief.

Date: `<Date>`  

`<Mentor Name>`  
`<Designation>`

---

## ACKNOWLEDGEMENT *(Page iii)*

I express my sincere gratitude to the Director, Head of the Department of Computer Science & Engineering, and faculty members of **Panipat Institute of Engineering & Technology (PIET), Samalkha, Panipat** for providing the academic environment, computing facilities, and continuous encouragement throughout the development of this project.

I am deeply indebted to my project guide and mentor, **`<Mentor Name, Designation>`**, for their invaluable guidance, constructive feedback, and technical insights on Data Structures, Graph Algorithms, and modular C programming, which were instrumental in shaping the **Emergency Vehicle Green Corridor System** from concept to working implementation.

I also extend my heartfelt thanks to my peers, laboratory staff, and family for their constant support and cooperation during the design, implementation, and testing phases of this work.

`<Student Name>`

---

## ABSTRACT *(Page iv)*

Urban traffic congestion significantly delays emergency response vehicles such as ambulances, cardiac units, and fire trucks, directly impacting life-saving outcomes during critical medical emergencies. The **Emergency Vehicle Green Corridor System** is a B.Tech Computer Science and Engineering Data Structures and Algorithms project designed to simulate and optimize emergency vehicle routing and traffic signal coordination across a municipal road network. Built without external backend frameworks, the core engine is implemented in modular **C (C11)** using manually constructed data structures: a weighted **Adjacency List Graph** representing 18 city intersections and 30 bidirectional roads, **Dijkstra's Algorithm** backed by an **Indexed Binary Min Heap** for fastest travel-time routing, **Breadth-First Search (BFS)** with a manually implemented **Circular FIFO Queue** for minimum-edge and alternate detour pathfinding, and a **Binary Max-Heap Priority Queue** with deterministic FIFO tie-breaking to dispatch multiple concurrent emergencies by urgency. A reference-counted **Traffic Signal Controller** simulates **Green Corridor** preemption by locking signals along active emergency routes to `GREEN`, quantifying signal waiting time saved compared to normal traffic cycles, and automatically recalculating affected routes whenever roads are dynamically blocked or reopened. Persistence across program restarts is achieved through structured **CSV file handling** (`signals.csv`, `roads.csv`, `hospitals.csv`, `emergency_history.csv`) alongside formatted Journey Report text generation. Finally, a lightweight **WinSock2 HTTP/1.1 server** written in C exposes JSON REST APIs to a responsive **HTML5, CSS3, and minimal JavaScript** control-room dashboard featuring an interactive city network map, route planner, signal monitor, road manager, emergency dispatch queue, and journey reports. All 10 automated backend test scenarios and live browser workflows passed without errors, demonstrating strong practical integration of classical graph theory, algorithmic optimization, systems programming in C, and web-based visualization.

---

## LIST OF FIGURES *(Page v)*

| Figure No. | Figure Name | Page No. |
| :--- | :--- | :---: |
| Figure 1.1 | Emergency Vehicle Green Corridor Conceptual Workflow | 2 |
| Figure 4.1 | System Architecture & Module Dependency Diagram | 14 |
| Figure 4.2 | Use Case Diagram — Dispatcher & Traffic Operator | 15 |
| Figure 4.3 | Sequence Diagram — Emergency Dispatch & Green Corridor Lock | 16 |
| Figure 4.4 | Sequence Diagram — Dynamic Road Blockage & Rerouting | 17 |
| Figure 4.5 | City Road Network Graph Topology (18 Intersections, 30 Roads) | 18 |
| Figure 7.1 | Live Web Dashboard & SVG City Road Network | 42 |
| Figure 7.2 | Route Planner — Dijkstra vs BFS & Alternate Routes | 44 |
| Figure 7.3 | Traffic Signal Monitor & Green Corridor Locking | 46 |
| Figure 7.4 | Journey Report & Waiting Time Comparison | 48 |

---

## LIST OF TABLES *(Page vi)*

| Table No. | Table Name | Page No. |
| :--- | :--- | :---: |
| Table 2.1 | Minimum Software Requirements | 7 |
| Table 2.2 | Minimum Hardware Requirements | 8 |
| Table 3.1 | Core C Backend Modules and Responsibilities | 11 |
| Table 3.2 | Registered City Hospitals and Connected Intersections | 12 |
| Table 4.1 | Time and Space Complexity of Implemented Algorithms | 20 |
| Table 4.2 | REST API Endpoints Exposed by C HTTP Server | 21 |
| Table 6.1 | White-Box Unit & Algorithmic Test Cases | 36 |
| Table 6.2 | Black-Box End-to-End Integration Test Cases | 38 |

---

## LIST OF GRAPHS *(Page vii)*

| Graph No. | Graph Name | Page No. |
| :--- | :--- | :---: |
| Graph 1.1 | City Road Network Adjacency Graph (18 Nodes, 30 Bidirectional Edges) | 4 |
| Graph 6.1 | Travel Time Comparison: Normal Traffic vs. Green Corridor (Route 4 → 12) | 40 |

---

## ABBREVIATIONS *(Page viii)*

| Abbreviation | Full Form |
| :--- | :--- |
| API | Application Programming Interface |
| BFS | Breadth-First Search |
| CLI | Command Line Interface |
| CPU | Central Processing Unit |
| CSE | Computer Science and Engineering |
| CSV | Comma-Separated Values |
| DFD | Data Flow Diagram |
| DSA | Data Structures and Algorithms |
| FIFO | First In, First Out |
| GCC | GNU Compiler Collection |
| GUI | Graphical User Interface |
| HTML / CSS / JS | HyperText Markup Language / Cascading Style Sheets / JavaScript |
| HTTP | Hypertext Transfer Protocol |
| I/O | Input / Output |
| JSON | JavaScript Object Notation |
| MinGW | Minimalist GNU for Windows |
| PQ | Priority Queue |
| RAM | Random Access Memory |
| REST | Representational State Transfer |
| SVG | Scalable Vector Graphics |
| TCP | Transmission Control Protocol |
| UI | User Interface |
| UML | Unified Modeling Language |

---

## CONTENTS

| Section / Chapter | Description | Page No. |
| :--- | :--- | :---: |
| — | Candidate's Declaration | i |
| — | Certificate | ii |
| — | Acknowledgement | iii |
| — | Abstract | iv |
| — | List of Figures | v |
| — | List of Tables | vi |
| — | List of Graphs | vii |
| — | Abbreviations | viii |
| **Chapter 1** | **Introduction** | **1** |
| 1.1 | Background and Motivation | 1 |
| 1.2 | Need for Green Corridor Systems | 2 |
| 1.3 | Objectives of the Project | 3 |
| 1.4 | Scope and City Network Model | 4 |
| **Chapter 2** | **Software and Hardware Requirements** | **7** |
| 2.1 | Software Requirements | 7 |
| 2.2 | Hardware Requirements | 8 |
| **Chapter 3** | **Software Requirement Analysis** | **9** |
| 3.1 | Problem Definition | 9 |
| 3.2 | Modules and Functionalities | 10 |
| **Chapter 4** | **Software Design** | **14** |
| 4.1 | System Architecture and Data Flow | 14 |
| 4.2 | UML Use Case and Sequence Diagrams | 15 |
| 4.3 | Data Structures & Complexity Analysis | 18 |
| 4.4 | HTTP REST API & CSV Schema Design | 21 |
| **Chapter 5** | **Coding / Code Templates** | **23** |
| 5.1 | Graph Representation (`graph.h`, `graph.c`) | 23 |
| 5.2 | Indexed Binary Min Heap (`minheap.h`, `minheap.c`) | 25 |
| 5.3 | Dijkstra Shortest-Time Router (`dijkstra.h`, `dijkstra.c`) | 26 |
| 5.4 | Manual Queue & BFS Alternate Routes (`bfs.h`, `bfs.c`) | 28 |
| 5.5 | Priority Queue & Emergency Manager (`priority_queue.h/.c`, `emergency.h/.c`) | 29 |
| 5.6 | Traffic Signal & Rerouting Controller (`traffic_signal.h/.c`) | 31 |
| 5.7 | File Handler & C HTTP Server (`file_handler.h/.c`, `server.c`) | 33 |
| **Chapter 6** | **Testing** | **36** |
| 6.1 | White-Box Testing | 36 |
| 6.2 | Black-Box & Integration Testing | 38 |
| 6.3 | Automated 10-Case Test Execution Summary | 40 |
| **Chapter 7** | **Output Screens** | **42** |
| **Chapter 8** | **Conclusions** | **50** |
| **Chapter 9** | **Further Enhancements / Recommendations** | **51** |
| — | **References** | **52** |
| **Appendix A** | **Sample CSV Datasets and Journey Report Output** | **53** |

---

# CHAPTER 1: INTRODUCTION

## 1.1 Background and Motivation

Rapid urbanization and growing vehicular density in modern cities have turned emergency medical and fire response into one of the most challenging real-time logistics problems. When an ambulance, cardiac critical-care unit, or fire rescue vehicle is dispatched during peak traffic hours, its total response time is governed not merely by the physical distance between the emergency site and the hospital, but by intersection signal delays, road congestion, and unexpected blockages such as accidents, waterlogging, or construction work.

A **Green Corridor** is a coordinated traffic management strategy in which traffic signals along a designated emergency route are temporarily preempted to `GREEN` ahead of an approaching emergency vehicle. By eliminating red-light stop-and-go delays at signalized intersections, emergency vehicles can traverse urban arterial corridors smoothly and safely, substantially lowering travel time during the critical "golden hour" of trauma and cardiac care.

From a Computer Science and Engineering perspective, building a Green Corridor simulation system is an ideal real-world application of **Data Structures and Algorithms (DSA)**. A city road map naturally forms a **weighted graph** where intersections are vertices and roads are weighted edges storing both distance and travel time. Computing the fastest route requires **Dijkstra's Shortest-Path Algorithm** backed by a **Min Heap**, discovering alternate routes when detours are needed leverages **Breadth-First Search (BFS)** with a **FIFO Queue**, managing simultaneous emergency calls requires a **Priority Queue**, and surviving mid-journey accidents requires **dynamic graph updates** and recalculation.

## 1.2 Need for Green Corridor Systems

Traditional static navigation tools suffer from three key limitations in emergency dispatch scenarios:
1. **Lack of Urgency Prioritization:** Standard navigation treats every vehicle identically. In an emergency dispatch center, a `CRITICAL` cardiac arrest ambulance must be routed and granted corridor clearance ahead of a `LOW` or `MEDIUM` priority transfer.
2. **Signal-Blind Routing:** Conventional shortest-path calculations consider only road travel time or distance without simulating or preempting intersection traffic signals. At five signalized junctions, red/yellow wait cycles alone can add two to three minutes of avoidable delay.
3. **Static Network Assumptions:** Accidents, fallen power lines, or sudden construction can close a road mid-journey. Without automatic detection of affected active vehicles and immediate corridor handoff to a detour path, emergency vehicles lose valuable minutes.

The **Emergency Vehicle Green Corridor System** addresses all three gaps inside a self-contained, transparent simulation platform written in **C11**, paired with an intuitive browser-based control dashboard.

## 1.3 Objectives of the Project

The primary objectives of this project are:
1. **Manual Implementation of Core Data Structures & Algorithms in C11:**
   - Implement a weighted **Adjacency List Graph** from scratch using dynamically allocated linked-list nodes (`AdjNode`) combined with an edge metadata table (`Road`).
   - Implement an **Indexed Binary Min Heap** (`pos[vertex]` mapping) to achieve $O((V + E) \log V)$ **Dijkstra's Algorithm** for fastest-time routing.
   - Implement a **Circular Array FIFO Queue** and **BFS** to calculate minimum-edge routes and explore distinct alternate detours.
   - Implement a **Binary Max-Heap Priority Queue** with FIFO tie-breaking for urgency-based emergency vehicle dispatch.
2. **Traffic Signal Preemption & Green Corridor Simulation:**
   - Model intersection signals (`RED`, `YELLOW`, `GREEN`) and simulate Green Corridor locking using reference counting so overlapping emergency routes maintain shared `GREEN` lights safely.
   - Quantify the exact waiting time saved (`normal_wait_sec - corridor_wait_sec`) and number of signal switches required.
3. **Dynamic Road Management & Automatic Rerouting:**
   - Allow operators to block or unblock roads with reasons, synchronize blockage across bidirectional adjacency edges, and automatically reroute affected active corridors (or recover unreachable ones when roads reopen).
4. **C File Handling & Data Persistence:**
   - Load and persist city intersections, signals, roads, hospitals, and emergency request history in CSV files (`data/*.csv`), and export formatted **Journey Reports** to `reports/`.
5. **Zero-Framework C Web Integration:**
   - Build a lightweight HTTP/1.1 server directly in C (`WinSock2`) serving an **HTML5, CSS3, and minimal JavaScript** frontend that retrieves 100% live data from the C backend.

## 1.4 Scope and City Network Model

To provide realistic multi-path behavior without artificial or hardcoded results, the project models a simulated city network (`data/signals.csv`, `data/roads.csv`, `data/hospitals.csv`) consisting of:
- **18 City Intersections** (IDs `0` to `17`), each storing name, signal availability, hospital flag, and 2D map coordinates `(x_coord, y_coord)`.
- **30 Bidirectional Roads** (IDs `1` to `30`, 60 directed edges in the adjacency list) with distances between `1.00 km` and `2.30 km` and travel times between `75 sec` and `240 sec`.
- **13 Signalized Intersections** cycling through `RED`, `YELLOW`, and `GREEN` states.
- **3 Hospitals**:
  - `H1`: **City General Hospital** at Intersection `5` (`420` beds)
  - `H2`: **St. Jude Trauma Center** at Intersection `12` (`310` beds)
  - `H3`: **Metro Heart Institute** at Intersection `17` (`250` beds)

Crucially, the dataset includes intentional **hop-count vs. travel-time tradeoffs**. For example, from `Old Market (4)` to `St. Jude Trauma Center (12)`, the 3-hop path `4 → 7 → 11 → 12` covers `5.10 km` in `465 sec` (due to heavy stadium traffic on Road `#19`, `240 sec`), whereas the 4-hop arterial path `4 → 3 → 6 → 8 → 12` covers `5.60 km` in `440 sec`. Consequently, **Dijkstra's Algorithm** selects the faster `440 sec` route while **BFS** identifies the 3-hop minimum-edge route, clearly illustrating the practical distinction between weighted and unweighted graph search.

---

# CHAPTER 2: SOFTWARE AND HARDWARE REQUIREMENTS

## 2.1 Software Requirements

The entire backend is built using standard **C11** and the Windows **WinSock2** socket library (`-lws2_32`), eliminating heavy external runtimes such as Node.js, Python, or Java.

| Component | Requirement / Specification | Purpose |
| :--- | :--- | :--- |
| Operating System | Windows 10 / Windows 11 (64-bit) | Host environment for MinGW GCC and WinSock2 server |
| C Compiler | MinGW GCC (`gcc 6.3.0` or higher, `-std=c11`) | Compiles modular C backend into native executable |
| Build Utility | `mingw32-make` (optional) or GCC CLI | Automates compilation, testing, and cleanup via `Makefile` |
| Networking Library | Windows Sockets 2 (`ws2_32`) | Powers local HTTP/1.1 TCP server in `server.c` |
| Frontend Standards | HTML5, CSS3, Vanilla ES6 JavaScript | Responsive 6-section control dashboard & SVG map |
| Web Browser | Google Chrome, Microsoft Edge, or Firefox | Renders dashboard at `http://127.0.0.1:8080` |
| Code Editor / IDE | Visual Studio Code (or any text editor) | Source editing and terminal execution |

*Table 2.1: Minimum Software Requirements*

## 2.2 Hardware Requirements

Because the C backend uses compact array-backed heaps and adjacency lists with $O(V + E)$ memory footprint, the application runs smoothly even on entry-level student hardware.

| Component | Minimum Specification | Recommended Specification |
| :--- | :--- | :--- |
| Processor | Dual-Core x86/x64 CPU (1.6 GHz) | Intel Core i3 / i5 or AMD Ryzen 3+ |
| RAM | 2 GB | 4 GB or higher |
| Disk Space | 50 MB free space | 200 MB (source, binary, CSV data, reports) |
| Display | 1280 × 720 resolution | 1920 × 1080 Full HD (zero horizontal scroll) |
| Network | Loopback interface (`127.0.0.1`) | Standard localhost TCP/IP stack |

*Table 2.2: Minimum Hardware Requirements*

---

# CHAPTER 3: SOFTWARE REQUIREMENT ANALYSIS

## 3.1 Problem Definition

Emergency dispatch centers require an integrated software simulation capable of accepting emergency vehicle requests, prioritizing them under multi-incident load, computing optimal hospital routes over a dynamic city road graph, coordinating traffic signals along the chosen corridor, handling sudden road closures without losing active vehicles, and persisting operational logs and journey reports to disk.

The core functional requirements are grouped as follows:
1. **Live Operations Dashboard:** Display real-time counts of total emergency requests, active vehicles, available roads, blocked roads, and active green corridors alongside an interactive city network map.
2. **Emergency Vehicle Registration & Priority Dispatch:** Register Vehicle ID, Vehicle Type, Starting Intersection, Destination Hospital, and Emergency Priority (`CRITICAL`, `HIGH`, `MEDIUM`, `LOW`), validating inputs and rejecting duplicate active vehicle IDs or invalid intersections.
3. **Smart Route Optimization:** Compute the fastest route (`Dijkstra`), display all intermediate intersections and road segments, total distance (`km`), estimated travel time (`sec`), and alternate routes (`BFS`).
4. **Green Corridor Simulation:** Identify traffic signals along the route, lock them to `GREEN`, cycle non-corridor signals (`RED`, `YELLOW`, `GREEN`), and display normal waiting time versus Green Corridor waiting time saved.
5. **Road Management:** List all 30 roads, block roads with custom reasons (accidents/construction), unblock roads, and automatically trigger rerouting for affected vehicles.
6. **Hospital Management & Journey Reports:** Store hospital IDs, names, connected intersections, and bed counts; view detailed journey metrics and save `.txt` reports using C file I/O.

## 3.2 Modules and Functionalities

The software architecture is partitioned into ten focused C backend modules and a decoupled three-file frontend:

| Module | Files | Core Responsibilities |
| :--- | :--- | :--- |
| **Graph Module** | `graph.h`, `graph.c` | Manages vertices (`Intersection`), edge metadata (`Road`), and linked adjacency lists (`AdjNode`); handles dynamic `is_blocked` synchronization. |
| **Min Heap Module** | `minheap.h`, `minheap.c` | Implements Indexed Binary Min Heap with `pos[]` array for $O(\log V)$ `decrease_key` and `extract_min`. |
| **Dijkstra Module** | `dijkstra.h`, `dijkstra.c` | Computes shortest travel-time route (`RouteResult`) skipping blocked edges and reconstructing path & road IDs. |
| **BFS Module** | `bfs.h`, `bfs.c` | Implements manual circular `Queue`, unweighted minimum-edge BFS, and non-mutating detour alternate route discovery. |
| **Priority Queue Module** | `priority_queue.h`, `priority_queue.c` | Implements Binary Max Heap ordering pending emergencies by priority level and arrival sequence. |
| **Emergency Module** | `emergency.h`, `emergency.c` | Manages `Hospital` registry, vehicle registration validation, request statuses, and dispatch lifecycle. |
| **Traffic Signal Module** | `traffic_signal.h`, `traffic_signal.c` | Manages signal state machine, reference-counted Green Corridor lock/release, wait-time comparison, and dynamic rerouting (`corridor_block_road_and_reroute`). |
| **File Handler Module** | `file_handler.h`, `file_handler.c` | Reads/writes CSV state files (`signals.csv`, `roads.csv`, `hospitals.csv`, `emergency_history.csv`) and exports `.txt` Journey Reports. |
| **HTTP Server Module** | `server.c` | Implements WinSock2 TCP HTTP/1.1 server serving static HTML/CSS/JS and JSON REST endpoints. |
| **Controller / CLI** | `main.c` | Initializes CSV data and launches Web Server mode (default), `--test` 10-case suite, or `--cli` interactive mode. |

*Table 3.1: Core C Backend Modules and Responsibilities*

| Hospital ID | Hospital Name | Connected Intersection | Total Beds |
| :---: | :--- | :--- | :---: |
| `1` | City General Hospital | `[5]` City General Hospital | 420 |
| `2` | St. Jude Trauma Center | `[12]` St. Jude Trauma Center | 310 |
| `3` | Metro Heart Institute | `[17]` Metro Heart Institute | 250 |

*Table 3.2: Registered City Hospitals and Connected Intersections*

---

# CHAPTER 4: SOFTWARE DESIGN

## 4.1 System Architecture and Data Flow

The system follows a clean layered architecture in which the browser frontend never embeds routing logic or hardcoded statistics. Every user interaction triggers an HTTP request (`GET` or `POST`) to `server.c`, which invokes the C DSA modules, updates in-memory state, persists changes to `data/*.csv` via `file_handler.c`, and returns fresh JSON to update the UI.

```mermaid
flowchart TB
    User["User / Traffic Operator (Browser UI)"] <-->|"HTTP GET/POST + JSON"| Server["server.c (WinSock2 HTTP/1.1 Server)"]
    Server --> EM["emergency.c + priority_queue.c"]
    Server --> TS["traffic_signal.c (Corridor & Rerouting)"]
    Server --> FH["file_handler.c (CSV & Report I/O)"]
    EM --> DJ["dijkstra.c + minheap.c"]
    Server --> BFS["bfs.c (Manual Queue + Detours)"]
    DJ --> GR["graph.c (Adjacency List + Roads)"]
    BFS --> GR
    TS --> GR
    FH <--> CSV[("data/*.csv & reports/*.txt")]
```

*Figure 4.1: System Architecture & Module Dependency Diagram*

## 4.2 UML Use Case and Sequence Diagrams

### Use Case Diagram

```mermaid
flowchart LR
    Op(["Traffic Operator / Dispatcher"])
    UC1(["View Live Dashboard & Network Map"])
    UC2(["Plan Fastest & Alternate Routes"])
    UC3(["Register Emergency Vehicle"])
    UC4(["Dispatch Highest-Priority Request"])
    UC5(["Monitor & Cycle Traffic Signals"])
    UC6(["Block / Unblock Roads & Reroute"])
    UC7(["Generate & Save Journey Report"])

    Op --> UC1
    Op --> UC2
    Op --> UC3
    Op --> UC4
    Op --> UC5
    Op --> UC6
    Op --> UC7
```

*Figure 4.2: Use Case Diagram — Dispatcher & Traffic Operator*

### Sequence Diagram — Emergency Dispatch & Green Corridor Activation

```mermaid
sequenceDiagram
    participant UI as Frontend Dashboard
    participant SRV as server.c
    participant EM as emergency.c / PQ
    participant DJ as dijkstra.c / MinHeap
    participant TS as traffic_signal.c
    participant FH as file_handler.c

    UI->>SRV: POST /api/requests (vehicle_id, start, hospital, priority)
    SRV->>EM: emergency_register_request() -> pq_push()
    SRV->>FH: file_save_all_data()
    SRV-->>UI: 200 OK (request_id)

    UI->>SRV: POST /api/dispatch
    SRV->>TS: corridor_dispatch_and_activate()
    TS->>EM: emergency_dispatch_next() -> pq_pop()
    EM->>DJ: dijkstra_find_fastest_route()
    DJ-->>EM: RouteResult (path, road_ids, time, dist)
    TS->>TS: signal_activate_corridor() (lock GREEN, preemption_count++)
    SRV->>FH: file_save_all_data()
    SRV-->>UI: 200 OK (vehicle_id, ACTIVE, time_saved_sec)
```

*Figure 4.3: Sequence Diagram — Emergency Dispatch & Green Corridor Lock*

### Sequence Diagram — Dynamic Road Blockage & Automatic Rerouting

```mermaid
sequenceDiagram
    participant UI as Frontend Road Manager
    participant SRV as server.c
    participant TS as traffic_signal.c
    participant GR as graph.c
    participant DJ as dijkstra.c

    UI->>SRV: POST /api/roads/block (road_id, reason)
    SRV->>TS: corridor_block_road_and_reroute()
    TS->>GR: graph_set_road_blocked(road_id, 1, reason)
    loop For each ACTIVE request using road_id
        TS->>TS: signal_deactivate_corridor(old route)
        TS->>DJ: dijkstra_find_fastest_route(start, dest)
        alt Detour Found
            TS->>TS: Update route, reroute_count++, signal_activate_corridor(new)
        else No Path Available
            TS->>TS: Mark STATUS_UNREACHABLE
        end
    end
    SRV-->>UI: 200 OK (affected_count, rerouted_count, unreachable_count)
```

*Figure 4.4: Sequence Diagram — Dynamic Road Blockage & Rerouting*

### City Network Graph Topology

```mermaid
graph LR
    0((0 Central Sq)) --- 1((1 North Stn))
    0 --- 3((3 Civic Ctr))
    0 --- 4((4 Old Mkt))
    0 --- 17((17 Metro Heart H3))
    1 --- 2((2 Univ Gate))
    1 --- 17
    2 --- 5((5 City General H1))
    2 --- 9((9 Botanical))
    3 --- 5
    3 --- 6((6 Tech Park))
    3 --- 4
    4 --- 7((7 Stadium))
    4 --- 16((16 West End))
    5 --- 6
    5 --- 8((8 River Bridge))
    5 --- 9
    6 --- 8
    6 --- 11((11 Industrial))
    7 --- 11
    7 --- 14((14 South Mkt))
    8 --- 10((10 Ring North))
    8 --- 12((12 St Jude H2))
    9 --- 10
    10 --- 12
    11 --- 12
    11 --- 13((13 Airport Exp))
    13 --- 14
    14 --- 15((15 Harbor View))
    15 --- 16
    16 --- 17
```

*Figure 4.5: City Road Network Graph Topology (18 Intersections, 30 Roads)*

## 4.3 Data Structures & Complexity Analysis

1. **Adjacency List (`Graph`):** Each intersection `u` (`0 <= u < MAX_INTERSECTIONS`) owns a singly linked list `adj_list[u]` of `AdjNode` records storing `road_id`, `dest`, `distance_km`, `travel_time_sec`, and `is_blocked`. Road metadata is stored in `roads[MAX_ROADS]` so bidirectional closures synchronize cleanly in one pass.
2. **Indexed Binary Min Heap (`MinHeap`):** Stores `{ vertex, dist }` in an array-based binary tree alongside `pos[MAX_INTERSECTIONS]`. The position map allows Dijkstra's relaxation step to check membership in $O(1)$ and update keys in-place in $O(\log V)$ without pushing duplicate vertices.
3. **Circular FIFO Queue (`Queue`):** Fixed-capacity circular buffer (`front`, `rear`, `count`) supporting $O(1)$ enqueue and dequeue operations for BFS.
4. **Binary Max-Heap Priority Queue (`PriorityQueue`):** Orders `PQNode { request_id, priority, sequence }` so highest urgency (`CRITICAL = 4`) pops first and ties break deterministically by lowest arrival `sequence`.

| Algorithm / Operation | Time Complexity | Space Complexity | Remarks |
| :--- | :--- | :--- | :--- |
| Graph Adjacency List Storage | $O(1)$ edge insert | $O(V + E)$ | 18 vertices, 60 directed nodes |
| `graph_set_road_blocked` | $O(V + E)$ | $O(1)$ | Updates `roads[]` and `adj_list[]` |
| `minheap_insert` / `decrease_key` / `extract_min` | $O(\log V)$ | $O(V)$ | Indexed via `pos[]` |
| **Dijkstra's Algorithm** (`dijkstra_find_fastest_route`) | $O((V + E) \log V)$ | $O(V)$ | Early termination at destination |
| **BFS Minimum-Edge** (`bfs_find_min_edge_route`) | $O(V + E)$ | $O(V)$ | Fewest intersections via `Queue` |
| **BFS Alternate Routes** (`bfs_find_alternate_routes`) | $O(P \cdot (V + E))$ | $O(V + M \cdot V)$ | Excludes 1 primary road per iteration |
| **Priority Queue** (`pq_push` / `pq_pop`) | $O(\log N)$ | $O(N)$ | Max heap with FIFO tie-breaker |
| **Corridor Activate / Deactivate** | $O(P)$ | $O(1)$ | Reference-counted `preemption_count` |
| **Dynamic Block & Reroute** | $O(V + E + A(V + E)\log V)$ | $O(V)$ | $A$ = active requests affected |

*Table 4.1: Time and Space Complexity of Implemented Algorithms*

## 4.4 HTTP REST API & CSV Schema Design

| Endpoint | Method | Purpose |
| :--- | :--- | :--- |
| `/`, `/style.css`, `/script.js` | `GET` | Serves static HTML5/CSS3/JS dashboard assets |
| `/api/state` | `GET` | Full JSON snapshot (stats, graph, hospitals, signals, PQ, requests) |
| `/api/route?src=&dest=` | `GET` | Dijkstra primary route, corridor simulation, BFS min-edge, alternates |
| `/api/requests` | `POST` | Validates and registers vehicle into `pending_pq` |
| `/api/dispatch` | `POST` | Dispatches top-priority request and locks Green Corridor |
| `/api/complete` | `POST` | Marks active journey completed and unlocks signals |
| `/api/roads/block` | `POST` | Blocks road with reason and reroutes affected active vehicles |
| `/api/roads/unblock` | `POST` | Unblocks road and recovers/upgrades affected vehicles |
| `/api/signals/cycle` | `POST` | Advances normal cycle on non-corridor traffic signals |
| `/api/reports/save` | `POST` | Writes formatted Journey Report `.txt` to `reports/` |
| `/api/reset` | `POST` | Reopens all roads and resets requests/signals to baseline |

*Table 4.2: REST API Endpoints Exposed by C HTTP Server*

---

# CHAPTER 5: CODING / CODE TEMPLATES

## 5.1 Graph Representation (`backend/graph.h`, `backend/graph.c`)

The `Graph` module defines `AdjNode`, `Intersection`, `Road`, and `Graph`. Bidirectional roads insert two directed `AdjNode` records sharing the same `road_id`.

```c
typedef struct AdjNode {
    int road_id;
    int dest;
    double distance_km;
    int travel_time_sec;
    int is_blocked;
    struct AdjNode *next;
} AdjNode;

typedef struct Intersection {
    int id;
    char name[MAX_NAME_LEN];
    int has_signal;
    int is_hospital;
    double x_coord;
    double y_coord;
    int active;
} Intersection;

typedef struct Road {
    int id;
    int src;
    int dest;
    char name[MAX_NAME_LEN];
    double distance_km;
    int travel_time_sec;
    int is_bidirectional;
    int is_blocked;
    char block_reason[MAX_REASON_LEN];
} Road;
```

Key functions:
- `Graph *graph_create(void)` / `void graph_destroy(Graph *g)`: Allocates and frees all adjacency list nodes cleanly.
- `int graph_add_intersection(...)`: Validates `id` bounds and duplicates before registering a vertex.
- `int graph_add_road(...)`: Validates endpoints, positive weights, and allocates forward/reverse `AdjNode` edges with rollback on failure.
- `int graph_set_road_blocked(Graph *g, int road_id, int blocked, const char *reason)`: Updates `roads[]` and calls `sync_adj_blocked_state` across `adj_list[]`.

## 5.2 Indexed Binary Min Heap (`backend/minheap.h`, `backend/minheap.c`)

```c
typedef struct HeapNode {
    int vertex;
    int dist;
} HeapNode;

typedef struct MinHeap {
    int size;
    int capacity;
    int pos[MAX_INTERSECTIONS];
    HeapNode nodes[MAX_INTERSECTIONS];
} MinHeap;
```

Key functions:
- `minheap_insert(MinHeap *h, int vertex, int dist)`: Inserts `(vertex, dist)` and restores heap order upward via `heapify_up`, updating `pos[vertex]`.
- `minheap_decrease_key(MinHeap *h, int vertex, int new_dist)`: Locates `h->pos[vertex]` in $O(1)$ and bubbles upward in $O(\log V)$.
- `minheap_extract_min(MinHeap *h)`: Swaps root with last element, clears `pos[root.vertex] = -1`, and restores heap order via `heapify_down`.

## 5.3 Dijkstra Shortest-Time Router (`backend/dijkstra.h`, `backend/dijkstra.c`)

```c
typedef struct RouteResult {
    int found;
    int src;
    int dest;
    int path[MAX_INTERSECTIONS];
    int road_ids[MAX_INTERSECTIONS];
    int path_length;
    int total_time_sec;
    double total_distance_km;
    int signal_count;
    char status_msg[128];
} RouteResult;
```

`dijkstra_find_fastest_route(const Graph *g, int src, int dest, RouteResult *result)` initializes `dist[v] = INF_TIME`, extracts minimum-time vertices from `MinHeap`, skips any edge where `edge->is_blocked == 1`, stops early when `u == dest`, and reconstructs `path[]`, `road_ids[]`, `total_distance_km`, and `signal_count`.

## 5.4 Manual Queue & BFS Alternate Routes (`backend/bfs.h`, `backend/bfs.c`)

```c
typedef struct Queue {
    int items[MAX_INTERSECTIONS];
    int front;
    int rear;
    int count;
} Queue;
```

Key functions:
- `queue_init`, `queue_enqueue`, `queue_dequeue`: Circular modulo-indexed FIFO queue operations.
- `bfs_find_route_excluding_road(const Graph *g, int src, int dest, int excluded_road_id, RouteResult *result)`: Runs BFS over unblocked edges while ignoring `excluded_road_id`.
- `bfs_find_alternate_routes(...)`: Collects the unconstrained BFS minimum-edge path plus distinct detours generated by excluding each segment of the primary route, deduplicates via `bfs_routes_are_equal`, and sorts alternates by `total_time_sec`.

## 5.5 Priority Queue & Emergency Manager (`backend/priority_queue.h/.c`, `backend/emergency.h/.c`)

```c
typedef struct PQNode {
    int request_id;
    int priority;
    unsigned long sequence;
} PQNode;
```

`has_higher_precedence(a, b)` enforces `a->priority > b->priority`, breaking ties with `a->sequence < b->sequence`. `EmergencyManager` validates registration inputs in `emergency_register_to_intersection`, pushes into `pending_pq`, and dispatches via `emergency_dispatch_next` (invoking Dijkstra and setting `STATUS_ACTIVE` or `STATUS_UNREACHABLE`).

## 5.6 Traffic Signal & Rerouting Controller (`backend/traffic_signal.h/.c`)

`TrafficSignal` maintains `base_state`, `current_state`, `normal_wait_sec`, `corridor_active`, and `preemption_count`.
- `signal_simulate_route`: Calculates `signals_changed`, `normal_wait_sec`, `corridor_wait_sec` (`0s`), and `time_saved_sec`.
- `signal_activate_corridor` / `signal_deactivate_corridor`: Increments/decrements `preemption_count` along `req->route.path` so shared junctions stay `GREEN` while any overlapping corridor remains active.
- `corridor_block_road_and_reroute` & `corridor_unblock_road_and_reroute`: Synchronizes `Graph`, releases old signal locks on affected active routes, recalculates routes via Dijkstra, and updates `reroute_count`.

## 5.7 File Handler & C HTTP Server (`backend/file_handler.h/.c`, `backend/server.c`)

- `file_handler.c` implements `split_csv_line` (preserving empty fields like blank `block_reason`), `file_load_all_data`, `file_save_all_data`, and `file_save_journey_report`.
- `server.c` initializes `WSAStartup`, binds TCP port `8080`, parses HTTP request lines and `application/x-www-form-urlencoded` bodies, routes static assets (`index.html`, `style.css`, `script.js`), and serializes live C state using a dynamically expanding `StrBuf` with JSON string escaping.

---

# CHAPTER 6: TESTING

## 6.1 White-Box Testing

White-box testing inspects internal branch logic, data structure invariants, heap properties, edge-relaxation skips on blocked edges, and input validation boundaries.

| Test ID | Module Tested | Condition / Path Verified | Expected Outcome | Actual Outcome |
| :--- | :--- | :--- | :--- | :--- |
| WB-01 | `graph.c` | Block Road `#9` (`3 <-> 5`) and inspect reverse edge `5 -> 3` | Both `roads[]` and `adj_list[]` reflect `is_blocked = 1` | **PASS** |
| WB-02 | `minheap.c` / `dijkstra.c` | Graph with `4 -> 12`: `440s` (4 hops) vs `465s` (3 hops) | Dijkstra relaxes 4-hop `440s` path via `decrease_key` | **PASS** |
| WB-03 | `bfs.c` | Same `4 -> 12` graph under unweighted BFS | BFS returns 3-hop `465s` minimum-edge path | **PASS** |
| WB-04 | `priority_queue.c` | Push `LOW`, `HIGH`, `CRITICAL`, `MEDIUM`, `CRITICAL` | Max-heap pops `CRITICAL` #1 before `CRITICAL` #2, then `HIGH` | **PASS** |
| WB-05 | `traffic_signal.c` | Overlapping corridors `AMB-201` & `FIRE-09` through node `3`; deactivate `AMB-201` | `preemption_count` drops `2 -> 1`; node `3` stays `GREEN` | **PASS** |
| WB-06 | `emergency.c` | Register duplicate active vehicle ID or invalid Hospital ID `99` | Rejected cleanly (`return 0`) without corrupting PQ | **PASS** |

*Table 6.1: White-Box Unit & Algorithmic Test Cases*

## 6.2 Black-Box & Integration Testing

Black-box testing validates end-to-end user requirements across CLI `--test`, HTTP REST endpoints, and live browser interactions on `http://127.0.0.1:8080`.

| Test ID | Scenario | Input / Action | Expected Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| BB-01 | Normal Emergency Route | Source `0`, Dest `5` | Fastest route `0 -> 3 -> 5` (`235s`, `2.90 km`) | **PASS** |
| BB-02 | No Route Available | Block Roads `#22`, `#24`, `#25`; query `0 -> 12` | Returns `found = 0` with unreachable message | **PASS** |
| BB-03 | Road Blocked Mid-Journey | Dispatch `4 -> 12` (`440s`); block Road `#17` | Rerouted to `4 -> 7 -> 11 -> 12` (`465s`, `reroutes = 1`) | **PASS** |
| BB-04 | Alternate Route Discovery | Query Route Planner `0 -> 5` | Primary (`235s`) + 2 BFS alternates (`335s`, `430s`) | **PASS** |
| BB-05 | Invalid Source/Destination | Query `(-1 -> 5)` and `(0 -> 99)` | Rejected with validation error | **PASS** |
| BB-06 | Restart Persistence | Block Road `#14`, dispatch `AMB-PERSIST`, reload into fresh structs | Road `#14` stays blocked; request & corridor restored | **PASS** |
| BB-07 | Web UI & Report Export | Register/dispatch `AMB-101` in browser; save report | SVG map highlights green corridor; `.txt` report created | **PASS** |

*Table 6.2: Black-Box End-to-End Integration Test Cases*

## 6.3 Automated 10-Case Test Execution Summary

Running `.\backend\green_corridor.exe --test` directly verifies all 10 required project test cases:

```text
============================================================
   EMERGENCY VEHICLE GREEN CORRIDOR SYSTEM - TEST SUITE
============================================================
[Test  1] Normal emergency route (0 -> 5): PASS (time=235s, dist=2.90km)
[Test  2] No route available (isolated node 12): PASS
[Test  3] Road blocked during journey (rerouted 440s -> 465s): PASS
[Test  4] Alternative route calculation (0 -> 5, found 2 alternates): PASS
[Test  5] Multiple emergency requests (3 queued): PASS
[Test  6] Priority ordering & FIFO tie-break (1st=AMB-CRIT, 2nd=AMB-M1): PASS
[Test  7] Invalid source/destination rejection: PASS
[Test  8] Travel-time vs hop tradeoff (Dijkstra=440s/5 nodes, BFS=465s/4 nodes): PASS
[Test  9] Green corridor activation & deactivation (saved=148s): PASS
[Test 10] Data persistence after restart: PASS
============================================================
   TEST SUMMARY: 10 / 10 PASSED
============================================================
```

```
Normal Traffic (Road 440s + Signal Waits 128s) : [████████████████████████████] 568 sec
Green Corridor (Road 440s + Signal Waits   0s) : [█████████████████████       ] 440 sec  (-128 sec saved)
```

*Graph 6.1: Travel Time Comparison: Normal Traffic vs. Green Corridor (Route 4 → 12)*

---

# CHAPTER 7: OUTPUT SCREENS

All user interface screens were verified live in a desktop browser (`1440×900`) connected to the C11 HTTP server at `http://127.0.0.1:8080`, with zero console errors and zero horizontal scrolling.

1. **Dashboard Overview & City Network Map (`screenshots/dashboard_overview.png`):** Displays the five live statistics cards (Total Requests, Active Vehicles, Available Roads, Blocked Roads, Active Green Corridors), the interactive SVG network showing all 18 intersections, 30 roads, 3 red hospital nodes, and live traffic signal indicators, alongside Active Green Corridors and Pending Priority Queue panels.
2. **Route Planner:** Allows selecting starting intersection, destination hospital/intersection, and priority; displays Dijkstra's fastest route (`5.60 km`, `440 sec`), Green Corridor savings (`128 sec` saved across 4 signal switches), BFS Minimum-Edge path (`3 hops`, `465 sec`), and alternate detours.
3. **Traffic Signal Monitor:** Displays all 13 signalized junctions with Base Cycle state, Live Signal Status (`RED`, `YELLOW`, `GREEN`), normal wait delay, and `ACTIVE` Green Corridor lock status.
4. **Road Management:** Lists all 30 bidirectional roads with one-click `Block` / `Unblock` actions and custom closure reasons.
5. **Emergency Requests & Priority Queue:** Provides vehicle registration with validation, live Max-Heap Priority Queue ordering, `Dispatch Highest Priority`, `Complete`, and `Report` actions.
6. **Journey Reports:** Displays normal vs. Green Corridor visual comparison bars and exports formatted `.txt` reports (`reports/report_req_1_AMB-101.txt`) via C file handling.

*(Note: Insert full-page color printouts of `screenshots/dashboard_overview.png` and captured views of Route Planner, Traffic Signal Monitor, Road Management, Emergency Requests, and Journey Reports in the printed bound report.)*

---

# CHAPTER 8: CONCLUSIONS

The **Emergency Vehicle Green Corridor System** successfully demonstrates how foundational Data Structures and Algorithms implemented manually in C11 can solve a real-world urban emergency traffic problem end to end. By combining an **Adjacency List Graph**, an **Indexed Binary Min Heap** for **Dijkstra's Algorithm**, a **Circular FIFO Queue** for **BFS** alternate routing, a **Binary Max-Heap Priority Queue** for urgency dispatch, and a reference-counted **Traffic Signal Preemption Engine**, the system consistently minimizes emergency response times while remaining resilient to dynamic road blockages.

Integration through a pure C **WinSock2 HTTP/1.1 server** and a clean **HTML5/CSS3/JS** control dashboard bridges low-level systems programming with modern web visualization without relying on external frameworks. All 10 automated backend test cases passed (`10 / 10`), CSV persistence across restarts was verified, and live browser testing confirmed accurate real-time behavior across every module.

---

# CHAPTER 9: FURTHER ENHANCEMENTS / RECOMMENDATIONS

1. **GPS & Vehicle Speed Telemetry:** Integrate real-time simulated GPS coordinates along each road segment so active vehicles visibly animate intersection-to-intersection on the SVG map.
2. **Time-Dependent Traffic Congestion Weights:** Vary edge `travel_time_sec` dynamically based on simulated peak/off-peak hours so Dijkstra adapts to rush-hour bottlenecks.
3. **Multi-Threaded HTTP Server & WebSockets:** Upgrade `server.c` with Windows threads or `select()`/`WSAPoll` event loops to push instant signal updates to multiple connected operator consoles simultaneously.
4. **A* (A-Star) Heuristic Routing:** Leverage the stored `(x_coord, y_coord)` coordinates of intersections as a Euclidean heuristic in A* search for faster pathfinding on larger city graphs ($1,000+$ intersections).
5. **Hospital Bed Capacity-Aware Dispatch:** Automatically route an ambulance to the nearest alternative hospital if the selected hospital's available emergency beds reach zero.

---

# REFERENCES

[1] T. H. Cormen, C. E. Leiserson, R. L. Rivest, and C. Stein, *Introduction to Algorithms*, 4th ed. Cambridge, MA, USA: MIT Press, 2022.  
[2] E. W. Dijkstra, "A note on two problems in connexion with graphs," *Numerische Mathematik*, vol. 1, no. 1, pp. 269–271, Dec. 1959.  
[3] B. W. Kernighan and D. M. Ritchie, *The C Programming Language*, 2nd ed. Englewood Cliffs, NJ, USA: Prentice Hall, 1988.  
[4] R. Sedgewick and K. Wayne, *Algorithms*, 4th ed. Boston, MA, USA: Addison-Wesley Professional, 2011.  
[5] Microsoft Learn, *Windows Sockets 2 (Winsock) Reference*. [Online]. Available: https://learn.microsoft.com/en-us/windows/win32/winsock/windows-sockets-start-page-2  
[6] MDN Web Docs, *HTML5, CSS3, and Fetch API Documentation*. [Online]. Available: https://developer.mozilla.org/

---

# APPENDIX A: SAMPLE CSV DATASETS AND JOURNEY REPORT OUTPUT

## A.1 Sample `data/hospitals.csv`
```csv
hospital_id,name,intersection_id,total_beds
1,City General Hospital,5,420
2,St. Jude Trauma Center,12,310
3,Metro Heart Institute,17,250
```

## A.2 Sample `data/roads.csv` (Excerpt)
```csv
road_id,src,dest,name,distance_km,travel_time_sec,is_bidirectional,is_blocked,block_reason
1,0,1,Station Road,1.40,110,1,0,
2,0,3,Central Avenue,1.20,95,1,0,
17,6,8,Riverfront Drive,1.40,105,1,0,
22,8,12,Trauma Express,1.30,90,1,0,
```

## A.3 Sample Generated Journey Report (`reports/report_req_1_AMB-101.txt`)
```text
============================================================
        EMERGENCY VEHICLE GREEN CORRIDOR JOURNEY REPORT     
============================================================
Request ID               : #1
Emergency Vehicle ID     : AMB-101
Vehicle Type             : Cardiac Unit
Priority Level           : CRITICAL
Status                   : ACTIVE
Source Intersection      : [4] Old Market
Destination              : [12] St. Jude Trauma Center (Hospital: St. Jude Trauma Center)
Reroutes Triggered       : 0
------------------------------------------------------------
Total Distance           : 5.60 km
Estimated Travel Time    : 440 sec (7.3 min)
Number of Intersections  : 5
Traffic Signals on Route : 5
Number of Signal Changes : 4
Normal Signal Wait Time  : 128 sec
Green Corridor Wait Time : 0 sec
Estimated Time Saved     : 128 sec (2.1 min)
------------------------------------------------------------
Selected Route:
   1. [ 4] Old Market               [SIGNAL]
       |-- Road #11 Heritage Street      (1.80 km, 160s)
   2. [ 3] Civic Center             [SIGNAL]
       |-- Road #10 Tech Corridor        (1.10 km, 85s)
   3. [ 6] Tech Park Gate           [SIGNAL]
       |-- Road #17 Riverfront Drive     (1.40 km, 105s)
   4. [ 8] River Bridge East        [SIGNAL]
       |-- Road #22 Trauma Express       (1.30 km, 90s)
   5. [12] St. Jude Trauma Center   [SIGNAL]
============================================================
```
