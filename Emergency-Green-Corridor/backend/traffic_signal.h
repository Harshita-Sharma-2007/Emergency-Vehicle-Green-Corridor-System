#ifndef TRAFFIC_SIGNAL_H
#define TRAFFIC_SIGNAL_H

#include "graph.h"
#include "dijkstra.h"
#include "emergency.h"

/*
 * traffic_signal.h
 * ----------------
 * Traffic Signal Controller & Green Corridor Simulation module.
 *
 * Concepts demonstrated:
 * - State machine for intersection signals (RED -> GREEN -> YELLOW -> RED).
 * - Green Corridor preemption using reference counting (`preemption_count`)
 *   so overlapping emergency routes keep shared junctions GREEN safely.
 * - Comparison of normal signal delay vs zero-wait Green Corridor travel.
 */

typedef enum SignalState {
    SIGNAL_RED = 0,
    SIGNAL_YELLOW = 1,
    SIGNAL_GREEN = 2
} SignalState;

typedef struct TrafficSignal {
    int intersection_id;
    int has_signal;
    SignalState base_state;       /* Normal traffic cycle state */
    SignalState current_state;    /* Live signal state (GREEN when preempted) */
    int normal_wait_sec;          /* Simulated wait at this junction in normal traffic */
    int corridor_active;          /* 1 if preempted by an active green corridor */
    int active_request_id;        /* Request ID holding preemption (0 if none) */
    int preemption_count;         /* Active corridors currently passing through */
} TrafficSignal;

typedef struct SignalManager {
    TrafficSignal signals[MAX_INTERSECTIONS];
    int total_signals;
    int active_corridors;
} SignalManager;

typedef struct CorridorSimulation {
    int signal_count;             /* Total traffic signals along the route */
    int signals_changed;          /* Signals that required RED/YELLOW -> GREEN switch */
    int normal_wait_sec;          /* Total signal waiting time in normal traffic */
    int corridor_wait_sec;        /* Total signal waiting time with green corridor */
    int time_saved_sec;           /* normal_wait_sec - corridor_wait_sec */
    int normal_total_sec;         /* Road travel time + normal signal wait */
    int corridor_total_sec;       /* Road travel time + corridor signal wait */
} CorridorSimulation;

/* Initialization & cycle simulation */
void signal_manager_init(SignalManager *sm, const Graph *g);
void signal_advance_normal_cycle(SignalManager *sm);

/* Pure route simulation (does not mutate live signals) */
void signal_simulate_route(const SignalManager *sm, const Graph *g,
                           const RouteResult *route, CorridorSimulation *sim);

/* Activate / deactivate green corridor for an active emergency request */
int signal_activate_corridor(SignalManager *sm, const Graph *g, EmergencyRequest *req);
int signal_deactivate_corridor(SignalManager *sm, EmergencyRequest *req);

/* Phase 6: Dynamic road blockage, rerouting & coordinated dispatch */
typedef struct RerouteSummary {
    int affected_count;       /* Active/unreachable requests impacted */
    int rerouted_count;       /* Requests successfully switched to a new/faster route */
    int unreachable_count;    /* Requests that became unreachable */
} RerouteSummary;

EmergencyRequest *corridor_dispatch_and_activate(Graph *g, EmergencyManager *mgr,
                                                 SignalManager *sm);
int corridor_complete_and_release(EmergencyManager *mgr, SignalManager *sm, int request_id);
int corridor_block_road_and_reroute(Graph *g, EmergencyManager *mgr, SignalManager *sm,
                                    int road_id, const char *reason,
                                    RerouteSummary *summary);
int corridor_unblock_road_and_reroute(Graph *g, EmergencyManager *mgr, SignalManager *sm,
                                      int road_id, RerouteSummary *summary);

/* Helpers & console output */
const char *signal_state_str(SignalState state);
void signal_print_monitor(const SignalManager *sm, const Graph *g);
void signal_print_corridor_comparison(const Graph *g, const EmergencyRequest *req,
                                      const CorridorSimulation *sim);

#endif /* TRAFFIC_SIGNAL_H */
