#include "traffic_signal.h"
#include <stdio.h>

/* Deterministic normal-traffic wait penalty based on intersection signal state */
static int compute_wait_for_state(SignalState state, int intersection_id) {
    switch (state) {
        case SIGNAL_RED:
            return 35 + (intersection_id % 3) * 5;   /* 35-45s red light delay */
        case SIGNAL_YELLOW:
            return 15 + (intersection_id % 2) * 5;   /* 15-20s clearance delay */
        case SIGNAL_GREEN:
            return 8;                                /* Minor queue clearance */
        default:
            return 0;
    }
}

void signal_manager_init(SignalManager *sm, const Graph *g) {
    if (sm == NULL) {
        return;
    }
    sm->total_signals = 0;
    sm->active_corridors = 0;

    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        TrafficSignal *sig = &sm->signals[i];
        sig->intersection_id = i;
        sig->has_signal = 0;
        sig->base_state = SIGNAL_RED;
        sig->current_state = SIGNAL_RED;
        sig->normal_wait_sec = 0;
        sig->corridor_active = 0;
        sig->active_request_id = 0;
        sig->preemption_count = 0;

        if (g != NULL && g->intersections[i].active && g->intersections[i].has_signal) {
            /* Seed varied initial signal states (RED, YELLOW, GREEN) */
            SignalState init_state = SIGNAL_RED;
            if (i % 3 == 1) {
                init_state = SIGNAL_YELLOW;
            } else if (i % 3 == 2) {
                init_state = SIGNAL_GREEN;
            }
            sig->has_signal = 1;
            sig->base_state = init_state;
            sig->current_state = init_state;
            sig->normal_wait_sec = compute_wait_for_state(init_state, i);
            sm->total_signals++;
        }
    }
}

void signal_advance_normal_cycle(SignalManager *sm) {
    if (sm == NULL) {
        return;
    }
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        TrafficSignal *sig = &sm->signals[i];
        if (!sig->has_signal) {
            continue;
        }
        /* Standard traffic cycle: RED -> GREEN -> YELLOW -> RED */
        if (sig->base_state == SIGNAL_RED) {
            sig->base_state = SIGNAL_GREEN;
        } else if (sig->base_state == SIGNAL_GREEN) {
            sig->base_state = SIGNAL_YELLOW;
        } else {
            sig->base_state = SIGNAL_RED;
        }
        sig->normal_wait_sec = compute_wait_for_state(sig->base_state, i);

        /* Preempted green corridor junctions stay locked GREEN */
        if (!sig->corridor_active) {
            sig->current_state = sig->base_state;
        }
    }
}

void signal_simulate_route(const SignalManager *sm, const Graph *g,
                           const RouteResult *route, CorridorSimulation *sim) {
    if (sim == NULL) {
        return;
    }
    sim->signal_count = 0;
    sim->signals_changed = 0;
    sim->normal_wait_sec = 0;
    sim->corridor_wait_sec = 0;
    sim->time_saved_sec = 0;
    sim->normal_total_sec = 0;
    sim->corridor_total_sec = 0;

    if (sm == NULL || g == NULL || route == NULL || !route->found) {
        return;
    }

    for (int i = 0; i < route->path_length; i++) {
        int id = route->path[i];
        if (id >= 0 && id < MAX_INTERSECTIONS && sm->signals[id].has_signal) {
            const TrafficSignal *sig = &sm->signals[id];
            sim->signal_count++;
            if (sig->base_state != SIGNAL_GREEN) {
                sim->signals_changed++;
            }
            sim->normal_wait_sec += sig->normal_wait_sec;
        }
    }

    /* Active green corridor eliminates intersection waiting delay */
    sim->corridor_wait_sec = 0;
    sim->time_saved_sec = sim->normal_wait_sec - sim->corridor_wait_sec;
    sim->normal_total_sec = route->total_time_sec + sim->normal_wait_sec;
    sim->corridor_total_sec = route->total_time_sec + sim->corridor_wait_sec;
}

int signal_activate_corridor(SignalManager *sm, const Graph *g, EmergencyRequest *req) {
    if (sm == NULL || g == NULL || req == NULL || !req->route.found) {
        return 0;
    }
    if (req->green_corridor_active) {
        return 1;
    }

    CorridorSimulation sim;
    signal_simulate_route(sm, g, &req->route, &sim);

    for (int i = 0; i < req->route.path_length; i++) {
        int id = req->route.path[i];
        if (id >= 0 && id < MAX_INTERSECTIONS && sm->signals[id].has_signal) {
            TrafficSignal *sig = &sm->signals[id];
            sig->preemption_count++;
            sig->corridor_active = 1;
            sig->current_state = SIGNAL_GREEN;
            sig->active_request_id = req->request_id;
        }
    }

    req->green_corridor_active = 1;
    req->signals_changed = sim.signals_changed;
    req->normal_wait_sec = sim.normal_wait_sec;
    req->corridor_wait_sec = sim.corridor_wait_sec;
    req->time_saved_sec = sim.time_saved_sec;
    sm->active_corridors++;
    return 1;
}

int signal_deactivate_corridor(SignalManager *sm, EmergencyRequest *req) {
    if (sm == NULL || req == NULL || !req->green_corridor_active) {
        return 0;
    }

    for (int i = 0; i < req->route.path_length; i++) {
        int id = req->route.path[i];
        if (id >= 0 && id < MAX_INTERSECTIONS && sm->signals[id].has_signal) {
            TrafficSignal *sig = &sm->signals[id];
            if (sig->preemption_count > 0) {
                sig->preemption_count--;
            }
            if (sig->preemption_count == 0) {
                sig->corridor_active = 0;
                sig->current_state = sig->base_state;
                sig->active_request_id = 0;
            }
        }
    }

    req->green_corridor_active = 0;
    if (sm->active_corridors > 0) {
        sm->active_corridors--;
    }
    return 1;
}

/* ---------- Phase 6: Dynamic Road Blockage & Automatic Rerouting ---------- */

static int route_uses_road(const RouteResult *route, int road_id) {
    if (route == NULL || !route->found || route->path_length < 2) {
        return 0;
    }
    for (int i = 0; i < route->path_length - 1; i++) {
        if (route->road_ids[i] == road_id) {
            return 1;
        }
    }
    return 0;
}

static void reset_summary(RerouteSummary *summary) {
    if (summary != NULL) {
        summary->affected_count = 0;
        summary->rerouted_count = 0;
        summary->unreachable_count = 0;
    }
}

EmergencyRequest *corridor_dispatch_and_activate(Graph *g, EmergencyManager *mgr,
                                                 SignalManager *sm) {
    EmergencyRequest *req = emergency_dispatch_next(mgr, g);
    if (req != NULL && req->status == STATUS_ACTIVE && sm != NULL) {
        signal_activate_corridor(sm, g, req);
    }
    return req;
}

int corridor_complete_and_release(EmergencyManager *mgr, SignalManager *sm, int request_id) {
    EmergencyRequest *req = emergency_find_request(mgr, request_id);
    if (req == NULL || req->status != STATUS_ACTIVE) {
        return 0;
    }
    if (sm != NULL && req->green_corridor_active) {
        signal_deactivate_corridor(sm, req);
    }
    return emergency_complete_request(mgr, request_id);
}

int corridor_block_road_and_reroute(Graph *g, EmergencyManager *mgr, SignalManager *sm,
                                    int road_id, const char *reason,
                                    RerouteSummary *summary) {
    reset_summary(summary);
    if (g == NULL || !graph_set_road_blocked(g, road_id, 1, reason)) {
        return 0;
    }
    if (mgr == NULL) {
        return 1;
    }

    for (int i = 0; i < mgr->num_requests; i++) {
        EmergencyRequest *req = &mgr->requests[i];
        if (req->status != STATUS_ACTIVE) {
            continue;
        }
        if (!route_uses_road(&req->route, road_id)) {
            continue;
        }

        if (summary != NULL) {
            summary->affected_count++;
        }

        /* Release old corridor signals before recomputing */
        if (sm != NULL && req->green_corridor_active) {
            signal_deactivate_corridor(sm, req);
        }

        RouteResult new_route;
        if (dijkstra_find_fastest_route(g, req->start_intersection,
                                        req->dest_intersection, &new_route)) {
            req->route = new_route;
            req->reroute_count++;
            if (sm != NULL) {
                signal_activate_corridor(sm, g, req);
            }
            if (summary != NULL) {
                summary->rerouted_count++;
            }
        } else {
            req->route = new_route;
            req->status = STATUS_UNREACHABLE;
            req->signals_changed = 0;
            req->normal_wait_sec = 0;
            req->corridor_wait_sec = 0;
            req->time_saved_sec = 0;
            if (summary != NULL) {
                summary->unreachable_count++;
            }
        }
    }
    return 1;
}

int corridor_unblock_road_and_reroute(Graph *g, EmergencyManager *mgr, SignalManager *sm,
                                      int road_id, RerouteSummary *summary) {
    reset_summary(summary);
    if (g == NULL || !graph_set_road_blocked(g, road_id, 0, NULL)) {
        return 0;
    }
    if (mgr == NULL) {
        return 1;
    }

    for (int i = 0; i < mgr->num_requests; i++) {
        EmergencyRequest *req = &mgr->requests[i];
        if (req->status != STATUS_ACTIVE && req->status != STATUS_UNREACHABLE) {
            continue;
        }

        RouteResult candidate;
        int found = dijkstra_find_fastest_route(g, req->start_intersection,
                                                req->dest_intersection, &candidate);

        if (req->status == STATUS_UNREACHABLE && found) {
            /* Recover previously stranded request */
            req->route = candidate;
            req->status = STATUS_ACTIVE;
            req->reroute_count++;
            if (sm != NULL) {
                signal_activate_corridor(sm, g, req);
            }
            if (summary != NULL) {
                summary->affected_count++;
                summary->rerouted_count++;
            }
        } else if (req->status == STATUS_ACTIVE && found &&
                   candidate.total_time_sec < req->route.total_time_sec) {
            /* Switch to faster route enabled by the reopened road */
            if (sm != NULL && req->green_corridor_active) {
                signal_deactivate_corridor(sm, req);
            }
            req->route = candidate;
            req->reroute_count++;
            if (sm != NULL) {
                signal_activate_corridor(sm, g, req);
            }
            if (summary != NULL) {
                summary->affected_count++;
                summary->rerouted_count++;
            }
        }
    }
    return 1;
}

const char *signal_state_str(SignalState state) {
    switch (state) {
        case SIGNAL_RED:    return "RED";
        case SIGNAL_YELLOW: return "YELLOW";
        case SIGNAL_GREEN:  return "GREEN";
        default:            return "UNKNOWN";
    }
}

void signal_print_monitor(const SignalManager *sm, const Graph *g) {
    if (sm == NULL) {
        return;
    }
    printf("\n=== Traffic Signal Monitor (%d Signals | %d Active Green Corridors) ===\n",
           sm->total_signals, sm->active_corridors);
    printf("%-4s | %-24s | %-7s | %-7s | %-15s | %-7s\n",
           "ID", "Intersection", "Base", "Current", "Green Corridor", "Wait(s)");
    printf("-----+--------------------------+---------+---------+-----------------+--------\n");
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        const TrafficSignal *sig = &sm->signals[i];
        if (!sig->has_signal) {
            continue;
        }
        const Intersection *inter = g ? graph_get_intersection(g, i) : NULL;
        printf("%-4d | %-24s | %-7s | %-7s | %-15s | %3ds\n",
               i,
               inter ? inter->name : "Unknown",
               signal_state_str(sig->base_state),
               signal_state_str(sig->current_state),
               sig->corridor_active ? "ACTIVE (LOCKED)" : "NORMAL",
               sig->corridor_active ? 0 : sig->normal_wait_sec);
    }
}

void signal_print_corridor_comparison(const Graph *g, const EmergencyRequest *req,
                                      const CorridorSimulation *sim) {
    if (req == NULL || sim == NULL) {
        return;
    }
    const Intersection *src = g ? graph_get_intersection(g, req->start_intersection) : NULL;
    const Intersection *dst = g ? graph_get_intersection(g, req->dest_intersection) : NULL;

    printf("\n=== Green Corridor Simulation: %s (%s -> %s) ===\n",
           req->vehicle_id,
           src ? src->name : "?",
           dst ? dst->name : "?");
    printf("Signals Along Route    : %d (%d switched RED/YELLOW -> GREEN)\n",
           sim->signal_count, sim->signals_changed);
    printf("Road Travel Time       : %d sec (%.1f min)\n",
           req->route.total_time_sec, req->route.total_time_sec / 60.0);
    printf("Normal Traffic Total   : %d sec (%d sec road + %d sec signal waits)\n",
           sim->normal_total_sec, req->route.total_time_sec, sim->normal_wait_sec);
    printf("Green Corridor Total   : %d sec (%d sec road + %d sec signal waits)\n",
           sim->corridor_total_sec, req->route.total_time_sec, sim->corridor_wait_sec);
    printf("Estimated Time Saved   : %d sec (%.1f min faster)\n",
           sim->time_saved_sec, sim->time_saved_sec / 60.0);
}
