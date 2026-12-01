#include "graph.h"
#include "dijkstra.h"
#include "bfs.h"
#include "priority_queue.h"
#include "emergency.h"
#include "traffic_signal.h"
#include "file_handler.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Implemented in server.c */
extern int server_start(Graph *g, EmergencyManager *mgr, SignalManager *sm,
                        const char *base_prefix, int port);

/*
 * main.c
 * ------
 * Entry point for the Emergency Vehicle Green Corridor System.
 *
 * Modes:
 *   green_corridor.exe [port]   -> Load CSV datasets & start C HTTP server (default 8080)
 *   green_corridor.exe --cli    -> Interactive console mode
 *   green_corridor.exe --test   -> Run all 10 required automated verification tests
 */

static int run_all_10_tests(const char *prefix) {
    int passed = 0;
    int total = 10;

    printf("============================================================\n");
    printf("   EMERGENCY VEHICLE GREEN CORRIDOR SYSTEM - TEST SUITE\n");
    printf("============================================================\n");

    Graph *g = graph_create();
    EmergencyManager mgr;
    SignalManager sm;
    if (g == NULL || !file_load_all_data(g, &mgr, &sm, prefix)) {
        fprintf(stderr, "Failed to initialize test graph from CSV.\n");
        graph_destroy(g);
        return 1;
    }
    /* Ensure clean test state */
    for (int i = 0; i < g->num_roads; i++) {
        graph_set_road_blocked(g, g->roads[i].id, 0, NULL);
    }
    emergency_manager_init(&mgr);
    emergency_load_sample_hospitals(&mgr, g);
    signal_manager_init(&sm, g);

    /* Test 1: Normal emergency route calculation */
    {
        RouteResult r;
        int ok = dijkstra_find_fastest_route(g, 0, 5, &r);
        int pass = (ok == 1 && r.found == 1 && r.total_time_sec == 235 && r.path_length == 3);
        printf("[Test  1] Normal emergency route (0 -> 5): %s (time=%ds, dist=%.2fkm)\n",
               pass ? "PASS" : "FAIL", r.total_time_sec, r.total_distance_km);
        if (pass) passed++;
    }

    /* Test 2: No route available */
    {
        RouteResult r;
        graph_set_road_blocked(g, 22, 1, "Flooding");
        graph_set_road_blocked(g, 24, 1, "Bridge repair");
        graph_set_road_blocked(g, 25, 1, "Downed line");
        int ok = dijkstra_find_fastest_route(g, 0, 12, &r);
        int pass = (ok == 0 && r.found == 0);
        printf("[Test  2] No route available (isolated node 12): %s\n",
               pass ? "PASS" : "FAIL");
        graph_set_road_blocked(g, 22, 0, NULL);
        graph_set_road_blocked(g, 24, 0, NULL);
        graph_set_road_blocked(g, 25, 0, NULL);
        if (pass) passed++;
    }

    /* Test 3: Road blocked during a journey -> auto reroute */
    {
        RerouteSummary sum;
        int id = emergency_register_request(&mgr, g, "AMB-T3", "Ambulance", 4, 2, PRIORITY_CRITICAL);
        EmergencyRequest *req = corridor_dispatch_and_activate(g, &mgr, &sm);
        int before_time = req ? req->route.total_time_sec : 0;
        corridor_block_road_and_reroute(g, &mgr, &sm, 17, "Mid-journey crash", &sum);
        int pass = (id > 0 && req != NULL && sum.affected_count == 1 &&
                    sum.rerouted_count == 1 && req->reroute_count == 1 &&
                    req->route.found == 1 && req->route.total_time_sec != before_time);
        printf("[Test  3] Road blocked during journey (rerouted %ds -> %ds): %s\n",
               before_time, req ? req->route.total_time_sec : 0, pass ? "PASS" : "FAIL");
        corridor_complete_and_release(&mgr, &sm, id);
        graph_set_road_blocked(g, 17, 0, NULL);
        if (pass) passed++;
    }

    /* Test 4: Alternative route calculation (BFS) */
    {
        RouteResult primary, alts[MAX_ALTERNATE_ROUTES];
        dijkstra_find_fastest_route(g, 0, 5, &primary);
        int alt_cnt = bfs_find_alternate_routes(g, 0, 5, &primary, alts, MAX_ALTERNATE_ROUTES);
        int pass = (alt_cnt >= 2 && !bfs_routes_are_equal(&primary, &alts[0]));
        printf("[Test  4] Alternative route calculation (0 -> 5, found %d alternates): %s\n",
               alt_cnt, pass ? "PASS" : "FAIL");
        if (pass) passed++;
    }

    /* Test 5: Multiple emergency requests */
    {
        emergency_manager_init(&mgr);
        emergency_load_sample_hospitals(&mgr, g);
        signal_manager_init(&sm, g);
        int id1 = emergency_register_request(&mgr, g, "AMB-M1", "Ambulance", 0, 1, PRIORITY_HIGH);
        int id2 = emergency_register_request(&mgr, g, "AMB-M2", "Cardiac Unit", 4, 2, PRIORITY_HIGH);
        int id3 = emergency_register_request(&mgr, g, "FIRE-M3", "Fire Truck", 16, 3, PRIORITY_MEDIUM);
        int pass = (id1 > 0 && id2 > 0 && id3 > 0 && pq_size(&mgr.pending_pq) == 3);
        printf("[Test  5] Multiple emergency requests (3 queued): %s\n",
               pass ? "PASS" : "FAIL");
        if (pass) passed++;
    }

    /* Test 6: Different emergency priorities (CRITICAL dispatches before HIGH/MEDIUM) */
    {
        int id_crit = emergency_register_request(&mgr, g, "AMB-CRIT", "Trauma", 13, 2, PRIORITY_CRITICAL);
        EmergencyRequest *first = corridor_dispatch_and_activate(g, &mgr, &sm);
        EmergencyRequest *second = corridor_dispatch_and_activate(g, &mgr, &sm);
        int pass = (first != NULL && first->request_id == id_crit &&
                    first->priority == PRIORITY_CRITICAL &&
                    second != NULL && strcmp(second->vehicle_id, "AMB-M1") == 0);
        printf("[Test  6] Priority ordering & FIFO tie-break (1st=%s, 2nd=%s): %s\n",
               first ? first->vehicle_id : "?",
               second ? second->vehicle_id : "?",
               pass ? "PASS" : "FAIL");
        if (pass) passed++;
    }

    /* Test 7: Invalid source or destination */
    {
        RouteResult r1, r2;
        int ok1 = dijkstra_find_fastest_route(g, -1, 5, &r1);
        int ok2 = dijkstra_find_fastest_route(g, 0, 99, &r2);
        int reg_bad = emergency_register_request(&mgr, g, "BAD-1", "Ambulance", 99, 1, PRIORITY_HIGH);
        int pass = (ok1 == 0 && ok2 == 0 && reg_bad == 0);
        printf("[Test  7] Invalid source/destination rejection: %s\n",
               pass ? "PASS" : "FAIL");
        if (pass) passed++;
    }

    /* Test 8: Multiple routes with different travel times (Dijkstra vs BFS 4 -> 12) */
    {
        RouteResult fast, hops;
        dijkstra_find_fastest_route(g, 4, 12, &fast);
        bfs_find_min_edge_route(g, 4, 12, &hops);
        int pass = (fast.found && hops.found &&
                    fast.total_time_sec < hops.total_time_sec &&
                    hops.path_length < fast.path_length);
        printf("[Test  8] Travel-time vs hop tradeoff (Dijkstra=%ds/%d nodes, BFS=%ds/%d nodes): %s\n",
               fast.total_time_sec, fast.path_length,
               hops.total_time_sec, hops.path_length,
               pass ? "PASS" : "FAIL");
        if (pass) passed++;
    }

    /* Test 9: Green corridor activation and deactivation */
    {
        emergency_manager_init(&mgr);
        emergency_load_sample_hospitals(&mgr, g);
        signal_manager_init(&sm, g);
        emergency_register_request(&mgr, g, "AMB-GC", "Cardiac", 0, 2, PRIORITY_CRITICAL);
        EmergencyRequest *req = corridor_dispatch_and_activate(g, &mgr, &sm);
        int active_before = (req && req->green_corridor_active == 1 &&
                             sm.active_corridors == 1 &&
                             sm.signals[3].current_state == SIGNAL_GREEN &&
                             req->time_saved_sec > 0);
        corridor_complete_and_release(&mgr, &sm, req->request_id);
        int after = (req->green_corridor_active == 0 && sm.active_corridors == 0 &&
                     sm.signals[3].corridor_active == 0);
        int pass = (active_before && after);
        printf("[Test  9] Green corridor activation & deactivation (saved=%ds): %s\n",
               req ? req->time_saved_sec : 0, pass ? "PASS" : "FAIL");
        if (pass) passed++;
    }

    /* Test 10: Data persistence after restarting the program */
    {
        emergency_manager_init(&mgr);
        emergency_load_sample_hospitals(&mgr, g);
        signal_manager_init(&sm, g);
        graph_set_road_blocked(g, 14, 1, "Persistence test");
        emergency_register_request(&mgr, g, "AMB-PERSIST", "Ambulance", 0, 1, PRIORITY_HIGH);
        corridor_dispatch_and_activate(g, &mgr, &sm);
        file_save_all_data(g, &mgr, &sm, prefix);

        Graph *g2 = graph_create();
        EmergencyManager mgr2;
        SignalManager sm2;
        file_load_all_data(g2, &mgr2, &sm2, prefix);
        const Road *r14 = graph_get_road(g2, 14);
        int pass = (g2 != NULL && r14 != NULL && r14->is_blocked == 1 &&
                    mgr2.num_requests == 1 &&
                    strcmp(mgr2.requests[0].vehicle_id, "AMB-PERSIST") == 0 &&
                    sm2.active_corridors == 1);
        printf("[Test 10] Data persistence after restart: %s\n", pass ? "PASS" : "FAIL");
        if (pass) passed++;

        /* Restore clean baseline CSVs after test */
        graph_set_road_blocked(g2, 14, 0, NULL);
        mgr2.num_requests = 0;
        mgr2.next_request_id = 1;
        pq_init(&mgr2.pending_pq);
        signal_manager_init(&sm2, g2);
        file_save_all_data(g2, &mgr2, &sm2, prefix);
        graph_destroy(g2);
    }

    graph_destroy(g);
    printf("============================================================\n");
    printf("   TEST SUMMARY: %d / %d PASSED\n", passed, total);
    printf("============================================================\n");
    return (passed == total) ? 0 : 1;
}

static void print_cli_menu(void) {
    printf("\n--- Emergency Green Corridor CLI ---\n");
    printf("1. View Intersections\n");
    printf("2. View All Roads\n");
    printf("3. Find Fastest Route (Dijkstra) & Alternates (BFS)\n");
    printf("4. Register Emergency Vehicle\n");
    printf("5. Dispatch Highest Priority Emergency\n");
    printf("6. Block Road & Reroute\n");
    printf("7. Unblock Road & Reroute\n");
    printf("8. View Traffic Signal Monitor\n");
    printf("9. Save Journey Report & CSV State\n");
    printf("0. Exit\n");
    printf("Choice: ");
}

static void run_cli_mode(Graph *g, EmergencyManager *mgr, SignalManager *sm,
                         const char *prefix) {
    int choice = -1;
    while (choice != 0) {
        print_cli_menu();
        if (scanf("%d", &choice) != 1) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {}
            choice = -1;
            continue;
        }
        if (choice == 1) {
            graph_print_intersections(g);
        } else if (choice == 2) {
            graph_print_roads(g);
        } else if (choice == 3) {
            int src, dest;
            RouteResult fastest, alts[MAX_ALTERNATE_ROUTES];
            printf("Source ID & Dest ID: ");
            if (scanf("%d %d", &src, &dest) == 2) {
                dijkstra_find_fastest_route(g, src, dest, &fastest);
                dijkstra_print_route(g, &fastest);
                int n = bfs_find_alternate_routes(g, src, dest, &fastest,
                                                  alts, MAX_ALTERNATE_ROUTES);
                bfs_print_alternate_routes(g, alts, n);
            }
        } else if (choice == 4) {
            char vid[MAX_VEH_ID_LEN], vtype[MAX_VEH_TYPE_LEN];
            int start, hosp, prio;
            printf("Vehicle ID (no spaces): ");
            scanf("%23s", vid);
            printf("Vehicle Type (no spaces): ");
            scanf("%31s", vtype);
            printf("Start Intersection ID, Hospital ID (1-3), Priority (1-4): ");
            if (scanf("%d %d %d", &start, &hosp, &prio) == 3) {
                int id = emergency_register_request(mgr, g, vid, vtype, start, hosp,
                                                    (EmergencyPriority)prio);
                printf(id > 0 ? "Registered Request #%d\n" : "Registration failed.\n", id);
            }
        } else if (choice == 5) {
            EmergencyRequest *r = corridor_dispatch_and_activate(g, mgr, sm);
            if (r != NULL) {
                dijkstra_print_route(g, &r->route);
            } else {
                printf("Pending queue is empty.\n");
            }
        } else if (choice == 6) {
            int rid;
            RerouteSummary s;
            printf("Road ID to block: ");
            if (scanf("%d", &rid) == 1) {
                corridor_block_road_and_reroute(g, mgr, sm, rid, "Blocked via CLI", &s);
                printf("Affected: %d | Rerouted: %d | Unreachable: %d\n",
                       s.affected_count, s.rerouted_count, s.unreachable_count);
            }
        } else if (choice == 7) {
            int rid;
            RerouteSummary s;
            printf("Road ID to unblock: ");
            if (scanf("%d", &rid) == 1) {
                corridor_unblock_road_and_reroute(g, mgr, sm, rid, &s);
                printf("Affected: %d | Rerouted/Recovered: %d\n",
                       s.affected_count, s.rerouted_count);
            }
        } else if (choice == 8) {
            signal_print_monitor(sm, g);
        } else if (choice == 9) {
            file_save_all_data(g, mgr, sm, prefix);
            printf("CSV state saved.\n");
        }
    }
}

int main(int argc, char *argv[]) {
    const char *prefix = file_detect_base_prefix();

    if (argc > 1 && strcmp(argv[1], "--test") == 0) {
        return run_all_10_tests(prefix);
    }

    Graph *city = graph_create();
    EmergencyManager mgr;
    SignalManager sm;

    if (city == NULL) {
        return 1;
    }

    if (!file_load_all_data(city, &mgr, &sm, prefix)) {
        printf("Warning: CSV files not found, loading built-in sample city.\n");
        graph_load_sample_city(city);
        emergency_manager_init(&mgr);
        emergency_load_sample_hospitals(&mgr, city);
        signal_manager_init(&sm, city);
    }

    if (argc > 1 && strcmp(argv[1], "--cli") == 0) {
        run_cli_mode(city, &mgr, &sm, prefix);
        file_save_all_data(city, &mgr, &sm, prefix);
    } else {
        int port = 8080;
        if (argc > 1 && atoi(argv[1]) > 0) {
            port = atoi(argv[1]);
        }
        server_start(city, &mgr, &sm, prefix, port);
    }

    graph_destroy(city);
    return 0;
}
