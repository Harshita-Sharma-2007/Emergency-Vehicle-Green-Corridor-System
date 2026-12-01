#include "file_handler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define MAKE_DIR(path) mkdir(path, 0755)
#endif

static void trim_newline(char *line) {
    if (line == NULL) {
        return;
    }
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[--len] = '\0';
    }
}

/* Split CSV line in-place into up to max_cols pointers, preserving empty fields */
static int split_csv_line(char *line, char *cols[], int max_cols) {
    if (line == NULL || cols == NULL || max_cols <= 0) {
        return 0;
    }
    int count = 0;
    char *ptr = line;
    cols[count++] = ptr;

    while (*ptr != '\0' && count < max_cols) {
        if (*ptr == ',') {
            *ptr = '\0';
            cols[count++] = ptr + 1;
        }
        ptr++;
    }
    return count;
}

static void write_sanitized_csv_field(FILE *fp, const char *text) {
    if (text == NULL) {
        return;
    }
    for (const char *p = text; *p != '\0'; p++) {
        fputc((*p == ',' || *p == '\n' || *p == '\r') ? ' ' : *p, fp);
    }
}

static SignalState parse_signal_state(const char *str) {
    if (str == NULL) {
        return SIGNAL_RED;
    }
    if (strcmp(str, "GREEN") == 0) {
        return SIGNAL_GREEN;
    }
    if (strcmp(str, "YELLOW") == 0) {
        return SIGNAL_YELLOW;
    }
    return SIGNAL_RED;
}

static int parse_wait_for_state(SignalState s, int id) {
    switch (s) {
        case SIGNAL_RED:    return 35 + (id % 3) * 5;
        case SIGNAL_YELLOW: return 15 + (id % 2) * 5;
        case SIGNAL_GREEN:  return 8;
        default:            return 0;
    }
}

const char *file_detect_base_prefix(void) {
    FILE *fp = fopen("data/roads.csv", "r");
    if (fp != NULL) {
        fclose(fp);
        return "";
    }
    fp = fopen("../data/roads.csv", "r");
    if (fp != NULL) {
        fclose(fp);
        return "../";
    }
    fp = fopen("Emergency-Green-Corridor/data/roads.csv", "r");
    if (fp != NULL) {
        fclose(fp);
        return "Emergency-Green-Corridor/";
    }
    return "";
}

int file_load_signals_and_intersections(Graph *g, SignalManager *sm, const char *filepath) {
    if (g == NULL || filepath == NULL) {
        return 0;
    }
    FILE *fp = fopen(filepath, "r");
    if (fp == NULL) {
        fprintf(stderr, "Error: Could not open '%s' for reading.\n", filepath);
        return 0;
    }

    graph_clear(g);

    char line[512];
    SignalState loaded_states[MAX_INTERSECTIONS];
    int has_loaded_state[MAX_INTERSECTIONS];
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        loaded_states[i] = SIGNAL_RED;
        has_loaded_state[i] = 0;
    }

    int line_num = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        trim_newline(line);
        line_num++;
        if (line_num == 1 || line[0] == '\0') {
            continue; /* Skip CSV header and blank lines */
        }

        char *cols[8];
        int ncols = split_csv_line(line, cols, 8);
        if (ncols < 7) {
            continue;
        }

        int id = atoi(cols[0]);
        const char *name = cols[1];
        int has_signal = atoi(cols[2]);
        int is_hospital = atoi(cols[3]);
        double x = atof(cols[4]);
        double y = atof(cols[5]);
        SignalState st = parse_signal_state(cols[6]);

        if (graph_add_intersection(g, id, name, has_signal, is_hospital, x, y)) {
            if (id >= 0 && id < MAX_INTERSECTIONS) {
                loaded_states[id] = st;
                has_loaded_state[id] = 1;
            }
        }
    }
    fclose(fp);

    if (sm != NULL) {
        signal_manager_init(sm, g);
        for (int i = 0; i < MAX_INTERSECTIONS; i++) {
            if (sm->signals[i].has_signal && has_loaded_state[i]) {
                sm->signals[i].base_state = loaded_states[i];
                sm->signals[i].current_state = loaded_states[i];
                sm->signals[i].normal_wait_sec = parse_wait_for_state(loaded_states[i], i);
            }
        }
    }
    return 1;
}

int file_load_roads(Graph *g, const char *filepath) {
    if (g == NULL || filepath == NULL) {
        return 0;
    }
    FILE *fp = fopen(filepath, "r");
    if (fp == NULL) {
        fprintf(stderr, "Error: Could not open '%s' for reading.\n", filepath);
        return 0;
    }

    char line[512];
    int line_num = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        trim_newline(line);
        line_num++;
        if (line_num == 1 || line[0] == '\0') {
            continue;
        }

        char *cols[10];
        int ncols = split_csv_line(line, cols, 10);
        if (ncols < 8) {
            continue;
        }

        int road_id = atoi(cols[0]);
        int src = atoi(cols[1]);
        int dest = atoi(cols[2]);
        const char *name = cols[3];
        double dist_km = atof(cols[4]);
        int time_sec = atoi(cols[5]);
        int bidir = atoi(cols[6]);
        int blocked = atoi(cols[7]);
        const char *reason = (ncols >= 9) ? cols[8] : "";

        if (graph_add_road(g, road_id, src, dest, name, dist_km, time_sec, bidir)) {
            if (blocked) {
                graph_set_road_blocked(g, road_id, 1, reason);
            }
        }
    }
    fclose(fp);
    return 1;
}

int file_load_hospitals(EmergencyManager *mgr, const Graph *g, const char *filepath) {
    if (mgr == NULL || g == NULL || filepath == NULL) {
        return 0;
    }
    FILE *fp = fopen(filepath, "r");
    if (fp == NULL) {
        fprintf(stderr, "Error: Could not open '%s' for reading.\n", filepath);
        return 0;
    }

    mgr->num_hospitals = 0;
    char line[512];
    int line_num = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        trim_newline(line);
        line_num++;
        if (line_num == 1 || line[0] == '\0') {
            continue;
        }

        char *cols[6];
        int ncols = split_csv_line(line, cols, 6);
        if (ncols < 4) {
            continue;
        }

        int id = atoi(cols[0]);
        const char *name = cols[1];
        int inter_id = atoi(cols[2]);
        int beds = atoi(cols[3]);

        emergency_register_hospital(mgr, g, id, name, inter_id, beds);
    }
    fclose(fp);
    return 1;
}

/* Parse '|' delimited route intersection IDs and rebuild road_ids[] */
static void parse_route_path(const Graph *g, EmergencyRequest *req, const char *path_str) {
    if (g == NULL || req == NULL || path_str == NULL || path_str[0] == '\0') {
        return;
    }
    char buf[512];
    strncpy(buf, path_str, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    int idx = 0;
    char *token = strtok(buf, "|");
    while (token != NULL && idx < MAX_INTERSECTIONS) {
        int inter_id = atoi(token);
        if (graph_is_valid_intersection(g, inter_id)) {
            req->route.path[idx++] = inter_id;
            if (g->intersections[inter_id].has_signal) {
                req->route.signal_count++;
            }
        }
        token = strtok(NULL, "|");
    }

    req->route.path_length = idx;
    if (idx > 0) {
        req->route.found = 1;
        for (int i = 0; i < idx - 1; i++) {
            const Road *r = graph_find_road_between(g, req->route.path[i], req->route.path[i + 1]);
            req->route.road_ids[i] = (r != NULL) ? r->id : 0;
        }
    }
}

int file_load_emergency_history(EmergencyManager *mgr, const Graph *g,
                                SignalManager *sm, const char *filepath) {
    if (mgr == NULL || g == NULL || filepath == NULL) {
        return 0;
    }
    FILE *fp = fopen(filepath, "r");
    if (fp == NULL) {
        /* History file may not exist yet on first run */
        return 0;
    }

    mgr->num_requests = 0;
    mgr->next_request_id = 1;
    pq_init(&mgr->pending_pq);

    char line[1024];
    int line_num = 0;
    int max_id = 0;

    while (fgets(line, sizeof(line), fp) != NULL && mgr->num_requests < MAX_REQUESTS) {
        trim_newline(line);
        line_num++;
        if (line_num == 1 || line[0] == '\0') {
            continue;
        }

        char *cols[18];
        int ncols = split_csv_line(line, cols, 18);
        if (ncols < 16) {
            continue;
        }

        EmergencyRequest *req = &mgr->requests[mgr->num_requests];
        req->request_id = atoi(cols[0]);
        if (req->request_id <= 0) {
            continue;
        }
        if (req->request_id > max_id) {
            max_id = req->request_id;
        }

        strncpy(req->vehicle_id, cols[1], MAX_VEH_ID_LEN - 1);
        req->vehicle_id[MAX_VEH_ID_LEN - 1] = '\0';

        strncpy(req->vehicle_type, cols[2], MAX_VEH_TYPE_LEN - 1);
        req->vehicle_type[MAX_VEH_TYPE_LEN - 1] = '\0';

        req->start_intersection = atoi(cols[3]);
        req->dest_intersection = atoi(cols[4]);
        req->hospital_id = atoi(cols[5]);
        req->priority = (EmergencyPriority)atoi(cols[6]);
        req->status = (RequestStatus)atoi(cols[7]);

        route_result_init(&req->route, req->start_intersection, req->dest_intersection);
        req->route.total_distance_km = atof(cols[8]);
        req->route.total_time_sec = atoi(cols[9]);
        req->signals_changed = atoi(cols[11]);
        req->normal_wait_sec = atoi(cols[12]);
        req->corridor_wait_sec = atoi(cols[13]);
        req->time_saved_sec = atoi(cols[14]);
        req->reroute_count = atoi(cols[15]);
        req->green_corridor_active = 0;

        if (ncols >= 17 && cols[16][0] != '\0') {
            parse_route_path(g, req, cols[16]);
        }

        if (req->status == STATUS_PENDING) {
            pq_push(&mgr->pending_pq, req->request_id, (int)req->priority);
        } else if (req->status == STATUS_ACTIVE && req->route.found && sm != NULL) {
            signal_activate_corridor(sm, g, req);
        }

        mgr->num_requests++;
    }

    mgr->next_request_id = max_id + 1;
    fclose(fp);
    return 1;
}

int file_save_signals(const Graph *g, const SignalManager *sm, const char *filepath) {
    if (g == NULL || filepath == NULL) {
        return 0;
    }
    FILE *fp = fopen(filepath, "w");
    if (fp == NULL) {
        fprintf(stderr, "Error: Could not open '%s' for writing.\n", filepath);
        return 0;
    }

    fprintf(fp, "id,name,has_signal,is_hospital,x_coord,y_coord,base_state\n");
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        if (!g->intersections[i].active) {
            continue;
        }
        const Intersection *inter = &g->intersections[i];
        SignalState st = SIGNAL_RED;
        if (sm != NULL && sm->signals[i].has_signal) {
            st = sm->signals[i].base_state;
        }
        fprintf(fp, "%d,", inter->id);
        write_sanitized_csv_field(fp, inter->name);
        fprintf(fp, ",%d,%d,%.0f,%.0f,%s\n",
                inter->has_signal,
                inter->is_hospital,
                inter->x_coord,
                inter->y_coord,
                signal_state_str(st));
    }

    fclose(fp);
    return 1;
}

int file_save_roads(const Graph *g, const char *filepath) {
    if (g == NULL || filepath == NULL) {
        return 0;
    }
    FILE *fp = fopen(filepath, "w");
    if (fp == NULL) {
        fprintf(stderr, "Error: Could not open '%s' for writing.\n", filepath);
        return 0;
    }

    fprintf(fp, "road_id,src,dest,name,distance_km,travel_time_sec,is_bidirectional,is_blocked,block_reason\n");
    for (int i = 0; i < g->num_roads; i++) {
        const Road *r = &g->roads[i];
        fprintf(fp, "%d,%d,%d,", r->id, r->src, r->dest);
        write_sanitized_csv_field(fp, r->name);
        fprintf(fp, ",%.2f,%d,%d,%d,",
                r->distance_km,
                r->travel_time_sec,
                r->is_bidirectional,
                r->is_blocked);
        if (r->is_blocked) {
            write_sanitized_csv_field(fp, r->block_reason);
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    return 1;
}

int file_save_hospitals(const EmergencyManager *mgr, const char *filepath) {
    if (mgr == NULL || filepath == NULL) {
        return 0;
    }
    FILE *fp = fopen(filepath, "w");
    if (fp == NULL) {
        fprintf(stderr, "Error: Could not open '%s' for writing.\n", filepath);
        return 0;
    }

    fprintf(fp, "hospital_id,name,intersection_id,total_beds\n");
    for (int i = 0; i < mgr->num_hospitals; i++) {
        const Hospital *h = &mgr->hospitals[i];
        if (!h->active) {
            continue;
        }
        fprintf(fp, "%d,", h->id);
        write_sanitized_csv_field(fp, h->name);
        fprintf(fp, ",%d,%d\n", h->intersection_id, h->total_beds);
    }

    fclose(fp);
    return 1;
}

int file_save_emergency_history(const EmergencyManager *mgr, const char *filepath) {
    if (mgr == NULL || filepath == NULL) {
        return 0;
    }
    FILE *fp = fopen(filepath, "w");
    if (fp == NULL) {
        fprintf(stderr, "Error: Could not open '%s' for writing.\n", filepath);
        return 0;
    }

    fprintf(fp, "request_id,vehicle_id,vehicle_type,start_intersection,dest_intersection,"
                "hospital_id,priority,status,total_distance_km,total_time_sec,"
                "path_length,signals_changed,normal_wait_sec,corridor_wait_sec,"
                "time_saved_sec,reroute_count,route_path\n");

    for (int i = 0; i < mgr->num_requests; i++) {
        const EmergencyRequest *req = &mgr->requests[i];
        fprintf(fp, "%d,", req->request_id);
        write_sanitized_csv_field(fp, req->vehicle_id);
        fprintf(fp, ",");
        write_sanitized_csv_field(fp, req->vehicle_type);
        fprintf(fp, ",%d,%d,%d,%d,%d,%.2f,%d,%d,%d,%d,%d,%d,%d,",
                req->start_intersection,
                req->dest_intersection,
                req->hospital_id,
                (int)req->priority,
                (int)req->status,
                req->route.found ? req->route.total_distance_km : 0.0,
                req->route.found ? req->route.total_time_sec : 0,
                req->route.found ? req->route.path_length : 0,
                req->signals_changed,
                req->normal_wait_sec,
                req->corridor_wait_sec,
                req->time_saved_sec,
                req->reroute_count);

        if (req->route.found && req->route.path_length > 0) {
            for (int p = 0; p < req->route.path_length; p++) {
                fprintf(fp, "%d", req->route.path[p]);
                if (p < req->route.path_length - 1) {
                    fprintf(fp, "|");
                }
            }
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    return 1;
}

int file_load_all_data(Graph *g, EmergencyManager *mgr, SignalManager *sm,
                       const char *base_prefix) {
    char signals_path[FILE_PATH_MAX];
    char roads_path[FILE_PATH_MAX];
    char hospitals_path[FILE_PATH_MAX];
    char history_path[FILE_PATH_MAX];
    const char *prefix = (base_prefix != NULL) ? base_prefix : "";

    snprintf(signals_path, sizeof(signals_path), "%sdata/signals.csv", prefix);
    snprintf(roads_path, sizeof(roads_path), "%sdata/roads.csv", prefix);
    snprintf(hospitals_path, sizeof(hospitals_path), "%sdata/hospitals.csv", prefix);
    snprintf(history_path, sizeof(history_path), "%sdata/emergency_history.csv", prefix);

    if (!file_load_signals_and_intersections(g, sm, signals_path)) {
        return 0;
    }
    if (!file_load_roads(g, roads_path)) {
        return 0;
    }
    emergency_manager_init(mgr);
    if (!file_load_hospitals(mgr, g, hospitals_path)) {
        emergency_load_sample_hospitals(mgr, g);
    }
    file_load_emergency_history(mgr, g, sm, history_path);
    return 1;
}

int file_save_all_data(const Graph *g, const EmergencyManager *mgr,
                       const SignalManager *sm, const char *base_prefix) {
    char signals_path[FILE_PATH_MAX];
    char roads_path[FILE_PATH_MAX];
    char hospitals_path[FILE_PATH_MAX];
    char history_path[FILE_PATH_MAX];
    const char *prefix = (base_prefix != NULL) ? base_prefix : "";

    snprintf(signals_path, sizeof(signals_path), "%sdata/signals.csv", prefix);
    snprintf(roads_path, sizeof(roads_path), "%sdata/roads.csv", prefix);
    snprintf(hospitals_path, sizeof(hospitals_path), "%sdata/hospitals.csv", prefix);
    snprintf(history_path, sizeof(history_path), "%sdata/emergency_history.csv", prefix);

    int ok1 = file_save_signals(g, sm, signals_path);
    int ok2 = file_save_roads(g, roads_path);
    int ok3 = file_save_hospitals(mgr, hospitals_path);
    int ok4 = file_save_emergency_history(mgr, history_path);
    return (ok1 && ok2 && ok3 && ok4);
}

int file_save_journey_report(const Graph *g, const EmergencyManager *mgr,
                             const EmergencyRequest *req, const char *reports_dir,
                             char *out_filepath, size_t max_path) {
    if (g == NULL || req == NULL || reports_dir == NULL) {
        return 0;
    }

    MAKE_DIR(reports_dir);

    /* Sanitize vehicle ID for safe filename creation */
    char safe_vid[MAX_VEH_ID_LEN];
    size_t k = 0;
    for (size_t i = 0; req->vehicle_id[i] != '\0' && k < sizeof(safe_vid) - 1; i++) {
        char ch = req->vehicle_id[i];
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
            (ch >= '0' && ch <= '9') || ch == '-' || ch == '_') {
            safe_vid[k++] = ch;
        } else {
            safe_vid[k++] = '_';
        }
    }
    safe_vid[k] = '\0';

    char filepath[FILE_PATH_MAX];
    snprintf(filepath, sizeof(filepath), "%s/report_req_%d_%s.txt",
             reports_dir, req->request_id, safe_vid);

    FILE *fp = fopen(filepath, "w");
    if (fp == NULL) {
        fprintf(stderr, "Error: Could not write report '%s'.\n", filepath);
        return 0;
    }

    const Intersection *src = graph_get_intersection(g, req->start_intersection);
    const Intersection *dst = graph_get_intersection(g, req->dest_intersection);
    const Hospital *hosp = (mgr && req->hospital_id > 0)
                           ? emergency_find_hospital(mgr, req->hospital_id)
                           : NULL;

    fprintf(fp, "============================================================\n");
    fprintf(fp, "        EMERGENCY VEHICLE GREEN CORRIDOR JOURNEY REPORT     \n");
    fprintf(fp, "============================================================\n");
    fprintf(fp, "Request ID               : #%d\n", req->request_id);
    fprintf(fp, "Emergency Vehicle ID     : %s\n", req->vehicle_id);
    fprintf(fp, "Vehicle Type             : %s\n", req->vehicle_type);
    fprintf(fp, "Priority Level           : %s\n", emergency_priority_str(req->priority));
    fprintf(fp, "Status                   : %s\n", emergency_status_str(req->status));
    fprintf(fp, "Source Intersection      : [%d] %s\n",
            req->start_intersection, src ? src->name : "Unknown");
    fprintf(fp, "Destination              : [%d] %s",
            req->dest_intersection,
            dst ? dst->name : "Unknown");
    if (hosp) {
        fprintf(fp, " (Hospital: %s)", hosp->name);
    }
    fprintf(fp, "\n");
    fprintf(fp, "Reroutes Triggered       : %d\n", req->reroute_count);
    fprintf(fp, "------------------------------------------------------------\n");

    if (req->route.found) {
        fprintf(fp, "Total Distance           : %.2f km\n", req->route.total_distance_km);
        fprintf(fp, "Estimated Travel Time    : %d sec (%.1f min)\n",
                req->route.total_time_sec, req->route.total_time_sec / 60.0);
        fprintf(fp, "Number of Intersections  : %d\n", req->route.path_length);
        fprintf(fp, "Traffic Signals on Route : %d\n", req->route.signal_count);
        fprintf(fp, "Number of Signal Changes : %d\n", req->signals_changed);
        fprintf(fp, "Normal Signal Wait Time  : %d sec\n", req->normal_wait_sec);
        fprintf(fp, "Green Corridor Wait Time : %d sec\n", req->corridor_wait_sec);
        fprintf(fp, "Estimated Time Saved     : %d sec (%.1f min)\n",
                req->time_saved_sec, req->time_saved_sec / 60.0);
        fprintf(fp, "------------------------------------------------------------\n");
        fprintf(fp, "Selected Route:\n");
        for (int i = 0; i < req->route.path_length; i++) {
            const Intersection *inter = graph_get_intersection(g, req->route.path[i]);
            fprintf(fp, "  %2d. [%2d] %-24s %s\n",
                    i + 1,
                    req->route.path[i],
                    inter ? inter->name : "Unknown",
                    (inter && inter->has_signal) ? "[SIGNAL]" : "");
            if (i < req->route.path_length - 1) {
                const Road *r = graph_get_road(g, req->route.road_ids[i]);
                if (r != NULL) {
                    fprintf(fp, "       |-- Road #%d %-20s (%.2f km, %ds)\n",
                            r->id, r->name, r->distance_km, r->travel_time_sec);
                }
            }
        }
    } else {
        fprintf(fp, "Route Status             : NO AVAILABLE ROUTE\n");
        fprintf(fp, "Details                  : %s\n", req->route.status_msg);
    }

    fprintf(fp, "============================================================\n");
    fclose(fp);

    if (out_filepath != NULL && max_path > 0) {
        strncpy(out_filepath, filepath, max_path - 1);
        out_filepath[max_path - 1] = '\0';
    }
    return 1;
}
