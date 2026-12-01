#include "emergency.h"
#include <stdio.h>
#include <string.h>

static void copy_str(char *dst, const char *src, size_t max_len) {
    if (dst == NULL || max_len == 0) {
        return;
    }
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    strncpy(dst, src, max_len - 1);
    dst[max_len - 1] = '\0';
}

void emergency_manager_init(EmergencyManager *mgr) {
    if (mgr == NULL) {
        return;
    }
    mgr->num_hospitals = 0;
    mgr->num_requests = 0;
    mgr->next_request_id = 1;
    pq_init(&mgr->pending_pq);

    for (int i = 0; i < MAX_HOSPITALS; i++) {
        mgr->hospitals[i].id = 0;
        mgr->hospitals[i].name[0] = '\0';
        mgr->hospitals[i].intersection_id = -1;
        mgr->hospitals[i].total_beds = 0;
        mgr->hospitals[i].active = 0;
    }
    for (int i = 0; i < MAX_REQUESTS; i++) {
        mgr->requests[i].request_id = 0;
        mgr->requests[i].vehicle_id[0] = '\0';
        mgr->requests[i].vehicle_type[0] = '\0';
        mgr->requests[i].start_intersection = -1;
        mgr->requests[i].dest_intersection = -1;
        mgr->requests[i].hospital_id = 0;
        mgr->requests[i].priority = PRIORITY_LOW;
        mgr->requests[i].status = STATUS_PENDING;
        route_result_init(&mgr->requests[i].route, -1, -1);
        mgr->requests[i].green_corridor_active = 0;
        mgr->requests[i].signals_changed = 0;
        mgr->requests[i].normal_wait_sec = 0;
        mgr->requests[i].corridor_wait_sec = 0;
        mgr->requests[i].time_saved_sec = 0;
        mgr->requests[i].reroute_count = 0;
    }
}

int emergency_register_hospital(EmergencyManager *mgr, const Graph *g,
                                int id, const char *name,
                                int intersection_id, int total_beds) {
    if (mgr == NULL || g == NULL || name == NULL || name[0] == '\0') {
        return 0;
    }
    if (mgr->num_hospitals >= MAX_HOSPITALS || id <= 0) {
        return 0;
    }
    if (!graph_is_valid_intersection(g, intersection_id)) {
        fprintf(stderr, "Error: Hospital '%s' references invalid intersection %d.\n",
                name, intersection_id);
        return 0;
    }
    if (emergency_find_hospital(mgr, id) != NULL) {
        return 0;
    }

    Hospital *h = &mgr->hospitals[mgr->num_hospitals];
    h->id = id;
    copy_str(h->name, name, MAX_NAME_LEN);
    h->intersection_id = intersection_id;
    h->total_beds = (total_beds > 0) ? total_beds : 100;
    h->active = 1;
    mgr->num_hospitals++;
    return 1;
}

void emergency_load_sample_hospitals(EmergencyManager *mgr, const Graph *g) {
    if (mgr == NULL || g == NULL) {
        return;
    }
    mgr->num_hospitals = 0;
    emergency_register_hospital(mgr, g, 1, "City General Hospital",  5,  420);
    emergency_register_hospital(mgr, g, 2, "St. Jude Trauma Center", 12, 310);
    emergency_register_hospital(mgr, g, 3, "Metro Heart Institute",  17, 250);
}

const Hospital *emergency_find_hospital(const EmergencyManager *mgr, int hospital_id) {
    if (mgr == NULL || hospital_id <= 0) {
        return NULL;
    }
    for (int i = 0; i < mgr->num_hospitals; i++) {
        if (mgr->hospitals[i].active && mgr->hospitals[i].id == hospital_id) {
            return &mgr->hospitals[i];
        }
    }
    return NULL;
}

int emergency_register_to_intersection(EmergencyManager *mgr, const Graph *g,
                                       const char *vehicle_id, const char *vehicle_type,
                                       int start_intersection, int dest_intersection,
                                       int hospital_id, EmergencyPriority priority) {
    if (mgr == NULL || g == NULL || vehicle_id == NULL || vehicle_type == NULL) {
        return 0;
    }
    if (vehicle_id[0] == '\0' || vehicle_type[0] == '\0') {
        fprintf(stderr, "Error: Vehicle ID and type cannot be empty.\n");
        return 0;
    }
    if (mgr->num_requests >= MAX_REQUESTS || pq_is_full(&mgr->pending_pq)) {
        fprintf(stderr, "Error: Emergency request capacity reached.\n");
        return 0;
    }
    if (!graph_is_valid_intersection(g, start_intersection) ||
        !graph_is_valid_intersection(g, dest_intersection)) {
        fprintf(stderr, "Error: Invalid start (%d) or destination (%d) intersection.\n",
                start_intersection, dest_intersection);
        return 0;
    }
    if (priority < PRIORITY_LOW || priority > PRIORITY_CRITICAL) {
        fprintf(stderr, "Error: Priority %d out of valid range [1..4].\n", (int)priority);
        return 0;
    }

    /* Prevent duplicate active/pending dispatch for the same vehicle ID */
    for (int i = 0; i < mgr->num_requests; i++) {
        const EmergencyRequest *existing = &mgr->requests[i];
        if ((existing->status == STATUS_PENDING || existing->status == STATUS_ACTIVE) &&
            strcmp(existing->vehicle_id, vehicle_id) == 0) {
            fprintf(stderr, "Error: Vehicle '%s' already has a pending or active request.\n",
                    vehicle_id);
            return 0;
        }
    }

    int req_id = mgr->next_request_id++;
    EmergencyRequest *req = &mgr->requests[mgr->num_requests];
    req->request_id = req_id;
    copy_str(req->vehicle_id, vehicle_id, MAX_VEH_ID_LEN);
    copy_str(req->vehicle_type, vehicle_type, MAX_VEH_TYPE_LEN);
    req->start_intersection = start_intersection;
    req->dest_intersection = dest_intersection;
    req->hospital_id = hospital_id;
    req->priority = priority;
    req->status = STATUS_PENDING;
    route_result_init(&req->route, start_intersection, dest_intersection);
    req->green_corridor_active = 0;
    req->signals_changed = 0;
    req->normal_wait_sec = 0;
    req->corridor_wait_sec = 0;
    req->time_saved_sec = 0;
    req->reroute_count = 0;

    if (!pq_push(&mgr->pending_pq, req_id, (int)priority)) {
        return 0;
    }

    mgr->num_requests++;
    return req_id;
}

int emergency_register_request(EmergencyManager *mgr, const Graph *g,
                               const char *vehicle_id, const char *vehicle_type,
                               int start_intersection, int hospital_id,
                               EmergencyPriority priority) {
    const Hospital *hosp = emergency_find_hospital(mgr, hospital_id);
    if (hosp == NULL) {
        fprintf(stderr, "Error: Hospital ID %d not found.\n", hospital_id);
        return 0;
    }
    return emergency_register_to_intersection(mgr, g, vehicle_id, vehicle_type,
                                              start_intersection, hosp->intersection_id,
                                              hospital_id, priority);
}

EmergencyRequest *emergency_find_request(EmergencyManager *mgr, int request_id) {
    if (mgr == NULL || request_id <= 0) {
        return NULL;
    }
    for (int i = 0; i < mgr->num_requests; i++) {
        if (mgr->requests[i].request_id == request_id) {
            return &mgr->requests[i];
        }
    }
    return NULL;
}

EmergencyRequest *emergency_dispatch_next(EmergencyManager *mgr, const Graph *g) {
    if (mgr == NULL || g == NULL || pq_is_empty(&mgr->pending_pq)) {
        return NULL;
    }

    PQNode top;
    if (!pq_pop(&mgr->pending_pq, &top)) {
        return NULL;
    }

    EmergencyRequest *req = emergency_find_request(mgr, top.request_id);
    if (req == NULL) {
        return NULL;
    }

    if (dijkstra_find_fastest_route(g, req->start_intersection,
                                    req->dest_intersection, &req->route)) {
        req->status = STATUS_ACTIVE;
    } else {
        req->status = STATUS_UNREACHABLE;
    }
    return req;
}

int emergency_complete_request(EmergencyManager *mgr, int request_id) {
    EmergencyRequest *req = emergency_find_request(mgr, request_id);
    if (req == NULL || req->status != STATUS_ACTIVE) {
        return 0;
    }
    req->status = STATUS_COMPLETED;
    req->green_corridor_active = 0;
    return 1;
}

void emergency_count_by_status(const EmergencyManager *mgr,
                               int *pending, int *active,
                               int *completed, int *unreachable) {
    int p = 0, a = 0, c = 0, u = 0;
    if (mgr != NULL) {
        for (int i = 0; i < mgr->num_requests; i++) {
            switch (mgr->requests[i].status) {
                case STATUS_PENDING:     p++; break;
                case STATUS_ACTIVE:      a++; break;
                case STATUS_COMPLETED:   c++; break;
                case STATUS_UNREACHABLE: u++; break;
            }
        }
    }
    if (pending)     *pending = p;
    if (active)      *active = a;
    if (completed)   *completed = c;
    if (unreachable) *unreachable = u;
}

const char *emergency_priority_str(EmergencyPriority p) {
    switch (p) {
        case PRIORITY_CRITICAL: return "CRITICAL";
        case PRIORITY_HIGH:     return "HIGH";
        case PRIORITY_MEDIUM:   return "MEDIUM";
        case PRIORITY_LOW:      return "LOW";
        default:                return "UNKNOWN";
    }
}

const char *emergency_status_str(RequestStatus s) {
    switch (s) {
        case STATUS_PENDING:     return "PENDING";
        case STATUS_ACTIVE:      return "ACTIVE";
        case STATUS_COMPLETED:   return "COMPLETED";
        case STATUS_UNREACHABLE: return "UNREACHABLE";
        default:                 return "UNKNOWN";
    }
}

void emergency_print_hospitals(const EmergencyManager *mgr, const Graph *g) {
    if (mgr == NULL) {
        return;
    }
    printf("\n=== Registered Hospitals (%d) ===\n", mgr->num_hospitals);
    printf("%-4s | %-26s | %-12s | %-5s\n", "ID", "Hospital Name", "Intersection", "Beds");
    printf("-----+----------------------------+--------------+------\n");
    for (int i = 0; i < mgr->num_hospitals; i++) {
        const Hospital *h = &mgr->hospitals[i];
        const Intersection *inter = g ? graph_get_intersection(g, h->intersection_id) : NULL;
        printf("%-4d | %-26s | [%2d] %-7s | %-5d\n",
               h->id, h->name, h->intersection_id,
               inter ? inter->name : "", h->total_beds);
    }
}

void emergency_print_pending_queue(const EmergencyManager *mgr, const Graph *g) {
    if (mgr == NULL) {
        return;
    }
    PQNode ordered[MAX_PQ_CAPACITY];
    int count = pq_get_sorted_snapshot(&mgr->pending_pq, ordered, MAX_PQ_CAPACITY);

    printf("\n=== Pending Priority Queue (%d Waiting) ===\n", count);
    if (count == 0) {
        printf("  Queue is empty.\n");
        return;
    }
    printf("%-5s | %-4s | %-10s | %-14s | %-9s | %-22s -> %-22s\n",
           "Order", "Req", "Vehicle", "Type", "Priority", "Start", "Destination");
    printf("------+------+------------+----------------+-----------+------------------------+------------------------\n");
    for (int i = 0; i < count; i++) {
        const EmergencyRequest *req = NULL;
        for (int r = 0; r < mgr->num_requests; r++) {
            if (mgr->requests[r].request_id == ordered[i].request_id) {
                req = &mgr->requests[r];
                break;
            }
        }
        if (req != NULL) {
            const Intersection *s = g ? graph_get_intersection(g, req->start_intersection) : NULL;
            const Intersection *d = g ? graph_get_intersection(g, req->dest_intersection) : NULL;
            printf("#%-4d | %-4d | %-10s | %-14s | %-9s | %-22s -> %-22s\n",
                   i + 1,
                   req->request_id,
                   req->vehicle_id,
                   req->vehicle_type,
                   emergency_priority_str(req->priority),
                   s ? s->name : "?",
                   d ? d->name : "?");
        }
    }
}

void emergency_print_all_requests(const EmergencyManager *mgr, const Graph *g) {
    if (mgr == NULL) {
        return;
    }
    printf("\n=== All Emergency Requests (%d Total) ===\n", mgr->num_requests);
    printf("%-4s | %-10s | %-14s | %-9s | %-11s | %-7s | %-8s\n",
           "Req", "Vehicle", "Type", "Priority", "Status", "Time(s)", "Dist(km)");
    printf("-----+------------+----------------+-----------+-------------+---------+---------\n");
    for (int i = 0; i < mgr->num_requests; i++) {
        const EmergencyRequest *req = &mgr->requests[i];
        const Intersection *s = g ? graph_get_intersection(g, req->start_intersection) : NULL;
        const Intersection *d = g ? graph_get_intersection(g, req->dest_intersection) : NULL;
        printf("%-4d | %-10s | %-14s | %-9s | %-11s | %-7d | %-8.2f  (%s -> %s)\n",
               req->request_id,
               req->vehicle_id,
               req->vehicle_type,
               emergency_priority_str(req->priority),
               emergency_status_str(req->status),
               req->route.found ? req->route.total_time_sec : 0,
               req->route.found ? req->route.total_distance_km : 0.0,
               s ? s->name : "?",
               d ? d->name : "?");
    }
}
