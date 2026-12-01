#ifndef EMERGENCY_H
#define EMERGENCY_H

#include "graph.h"
#include "dijkstra.h"
#include "priority_queue.h"

/*
 * emergency.h
 * -----------
 * Emergency Vehicle Registration, Hospital Registry & Request Dispatch module.
 *
 * Concepts demonstrated:
 * - Structured management of hospitals and emergency vehicles.
 * - Integration of Max-Priority Queue for urgency-based emergency dispatch.
 * - Tracking request lifecycle: PENDING -> ACTIVE -> COMPLETED (or UNREACHABLE).
 */

#define MAX_HOSPITALS 16
#define MAX_REQUESTS 64
#define MAX_VEH_ID_LEN 24
#define MAX_VEH_TYPE_LEN 32

typedef enum EmergencyPriority {
    PRIORITY_LOW = 1,
    PRIORITY_MEDIUM = 2,
    PRIORITY_HIGH = 3,
    PRIORITY_CRITICAL = 4
} EmergencyPriority;

typedef enum RequestStatus {
    STATUS_PENDING = 0,
    STATUS_ACTIVE = 1,
    STATUS_COMPLETED = 2,
    STATUS_UNREACHABLE = 3
} RequestStatus;

typedef struct Hospital {
    int id;
    char name[MAX_NAME_LEN];
    int intersection_id;
    int total_beds;
    int active;
} Hospital;

typedef struct EmergencyRequest {
    int request_id;
    char vehicle_id[MAX_VEH_ID_LEN];
    char vehicle_type[MAX_VEH_TYPE_LEN];
    int start_intersection;
    int dest_intersection;
    int hospital_id;          /* 0 if routing to a non-hospital intersection */
    EmergencyPriority priority;
    RequestStatus status;
    RouteResult route;
    int green_corridor_active;
    int signals_changed;      /* Signal lights switched from RED/YELLOW to GREEN */
    int normal_wait_sec;      /* Estimated signal waiting time without corridor */
    int corridor_wait_sec;    /* Signal waiting time with green corridor */
    int time_saved_sec;       /* Estimated waiting time saved */
    int reroute_count;        /* Incremented in Phase 6 dynamic rerouting */
} EmergencyRequest;

typedef struct EmergencyManager {
    Hospital hospitals[MAX_HOSPITALS];
    int num_hospitals;
    EmergencyRequest requests[MAX_REQUESTS];
    int num_requests;
    int next_request_id;
    PriorityQueue pending_pq;
} EmergencyManager;

/* Initialization */
void emergency_manager_init(EmergencyManager *mgr);

/* Hospital management */
int emergency_register_hospital(EmergencyManager *mgr, const Graph *g,
                                int id, const char *name,
                                int intersection_id, int total_beds);
void emergency_load_sample_hospitals(EmergencyManager *mgr, const Graph *g);
const Hospital *emergency_find_hospital(const EmergencyManager *mgr, int hospital_id);

/* Emergency vehicle registration & dispatch */
int emergency_register_request(EmergencyManager *mgr, const Graph *g,
                               const char *vehicle_id, const char *vehicle_type,
                               int start_intersection, int hospital_id,
                               EmergencyPriority priority);

int emergency_register_to_intersection(EmergencyManager *mgr, const Graph *g,
                                       const char *vehicle_id, const char *vehicle_type,
                                       int start_intersection, int dest_intersection,
                                       int hospital_id, EmergencyPriority priority);

EmergencyRequest *emergency_dispatch_next(EmergencyManager *mgr, const Graph *g);
int emergency_complete_request(EmergencyManager *mgr, int request_id);
EmergencyRequest *emergency_find_request(EmergencyManager *mgr, int request_id);

/* Status & reporting helpers */
void emergency_count_by_status(const EmergencyManager *mgr,
                               int *pending, int *active,
                               int *completed, int *unreachable);
const char *emergency_priority_str(EmergencyPriority p);
const char *emergency_status_str(RequestStatus s);

void emergency_print_hospitals(const EmergencyManager *mgr, const Graph *g);
void emergency_print_pending_queue(const EmergencyManager *mgr, const Graph *g);
void emergency_print_all_requests(const EmergencyManager *mgr, const Graph *g);

#endif /* EMERGENCY_H */
