#include "graph.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Safely copy string into fixed buffer with guaranteed null termination */
static void safe_copy(char *dest, const char *src, size_t max_len) {
    if (dest == NULL || max_len == 0) {
        return;
    }
    if (src == NULL) {
        dest[0] = '\0';
        return;
    }
    strncpy(dest, src, max_len - 1);
    dest[max_len - 1] = '\0';
}

/* Create and insert a single directed adjacency node at the head of adj_list[src] */
static int insert_adj_edge(Graph *g, int road_id, int src, int dest,
                           double distance_km, int travel_time_sec) {
    AdjNode *node = (AdjNode *)malloc(sizeof(AdjNode));
    if (node == NULL) {
        fprintf(stderr, "Error: Memory allocation failed for AdjNode.\n");
        return 0;
    }
    node->road_id = road_id;
    node->dest = dest;
    node->distance_km = distance_km;
    node->travel_time_sec = travel_time_sec;
    node->is_blocked = 0;
    node->next = g->adj_list[src];
    g->adj_list[src] = node;
    return 1;
}

/* Synchronize blocked flag on all adjacency list edges belonging to road_id */
static void sync_adj_blocked_state(Graph *g, int road_id, int blocked) {
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        AdjNode *curr = g->adj_list[i];
        while (curr != NULL) {
            if (curr->road_id == road_id) {
                curr->is_blocked = blocked ? 1 : 0;
            }
            curr = curr->next;
        }
    }
}

Graph *graph_create(void) {
    Graph *g = (Graph *)malloc(sizeof(Graph));
    if (g == NULL) {
        fprintf(stderr, "Error: Memory allocation failed for Graph.\n");
        return NULL;
    }
    graph_init(g);
    return g;
}

void graph_init(Graph *g) {
    if (g == NULL) {
        return;
    }
    g->num_intersections = 0;
    g->num_roads = 0;
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        g->intersections[i].id = i;
        g->intersections[i].name[0] = '\0';
        g->intersections[i].has_signal = 0;
        g->intersections[i].is_hospital = 0;
        g->intersections[i].x_coord = 0.0;
        g->intersections[i].y_coord = 0.0;
        g->intersections[i].active = 0;
        g->adj_list[i] = NULL;
    }
    for (int i = 0; i < MAX_ROADS; i++) {
        g->roads[i].id = 0;
        g->roads[i].src = -1;
        g->roads[i].dest = -1;
        g->roads[i].name[0] = '\0';
        g->roads[i].distance_km = 0.0;
        g->roads[i].travel_time_sec = 0;
        g->roads[i].is_bidirectional = 1;
        g->roads[i].is_blocked = 0;
        g->roads[i].block_reason[0] = '\0';
    }
}

void graph_clear(Graph *g) {
    if (g == NULL) {
        return;
    }
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        AdjNode *curr = g->adj_list[i];
        while (curr != NULL) {
            AdjNode *temp = curr;
            curr = curr->next;
            free(temp);
        }
        g->adj_list[i] = NULL;
    }
    graph_init(g);
}

void graph_destroy(Graph *g) {
    if (g == NULL) {
        return;
    }
    graph_clear(g);
    free(g);
}

int graph_add_intersection(Graph *g, int id, const char *name,
                           int has_signal, int is_hospital,
                           double x_coord, double y_coord) {
    if (g == NULL || name == NULL || name[0] == '\0') {
        return 0;
    }
    if (id < 0 || id >= MAX_INTERSECTIONS) {
        fprintf(stderr, "Error: Intersection ID %d out of range [0, %d).\n",
                id, MAX_INTERSECTIONS);
        return 0;
    }
    if (g->intersections[id].active) {
        fprintf(stderr, "Error: Intersection ID %d already exists.\n", id);
        return 0;
    }

    g->intersections[id].id = id;
    safe_copy(g->intersections[id].name, name, MAX_NAME_LEN);
    g->intersections[id].has_signal = has_signal ? 1 : 0;
    g->intersections[id].is_hospital = is_hospital ? 1 : 0;
    g->intersections[id].x_coord = x_coord;
    g->intersections[id].y_coord = y_coord;
    g->intersections[id].active = 1;
    g->num_intersections++;
    return 1;
}

int graph_add_road(Graph *g, int road_id, int src, int dest,
                   const char *name, double distance_km,
                   int travel_time_sec, int is_bidirectional) {
    if (g == NULL || name == NULL || name[0] == '\0') {
        return 0;
    }
    if (g->num_roads >= MAX_ROADS) {
        fprintf(stderr, "Error: Maximum road capacity (%d) reached.\n", MAX_ROADS);
        return 0;
    }
    if (!graph_is_valid_intersection(g, src) || !graph_is_valid_intersection(g, dest)) {
        fprintf(stderr, "Error: Invalid endpoints (%d -> %d) for road '%s'.\n",
                src, dest, name);
        return 0;
    }
    if (src == dest) {
        fprintf(stderr, "Error: Self-loop road at intersection %d is not allowed.\n", src);
        return 0;
    }
    if (distance_km <= 0.0 || travel_time_sec <= 0) {
        fprintf(stderr, "Error: Road '%s' must have positive distance and travel time.\n", name);
        return 0;
    }
    if (road_id <= 0 || graph_get_road(g, road_id) != NULL) {
        fprintf(stderr, "Error: Road ID %d is invalid or already exists.\n", road_id);
        return 0;
    }

    if (!insert_adj_edge(g, road_id, src, dest, distance_km, travel_time_sec)) {
        return 0;
    }
    if (is_bidirectional) {
        if (!insert_adj_edge(g, road_id, dest, src, distance_km, travel_time_sec)) {
            /* Roll back the forward edge on allocation failure */
            AdjNode *first = g->adj_list[src];
            if (first != NULL && first->road_id == road_id) {
                g->adj_list[src] = first->next;
                free(first);
            }
            return 0;
        }
    }

    Road *r = &g->roads[g->num_roads];
    r->id = road_id;
    r->src = src;
    r->dest = dest;
    safe_copy(r->name, name, MAX_NAME_LEN);
    r->distance_km = distance_km;
    r->travel_time_sec = travel_time_sec;
    r->is_bidirectional = is_bidirectional ? 1 : 0;
    r->is_blocked = 0;
    r->block_reason[0] = '\0';
    g->num_roads++;
    return 1;
}

int graph_is_valid_intersection(const Graph *g, int id) {
    if (g == NULL || id < 0 || id >= MAX_INTERSECTIONS) {
        return 0;
    }
    return g->intersections[id].active;
}

const Intersection *graph_get_intersection(const Graph *g, int id) {
    if (!graph_is_valid_intersection(g, id)) {
        return NULL;
    }
    return &g->intersections[id];
}

const Road *graph_get_road(const Graph *g, int road_id) {
    if (g == NULL || road_id <= 0) {
        return NULL;
    }
    for (int i = 0; i < g->num_roads; i++) {
        if (g->roads[i].id == road_id) {
            return &g->roads[i];
        }
    }
    return NULL;
}

const Road *graph_find_road_between(const Graph *g, int src, int dest) {
    if (!graph_is_valid_intersection(g, src) || !graph_is_valid_intersection(g, dest)) {
        return NULL;
    }
    for (int i = 0; i < g->num_roads; i++) {
        const Road *r = &g->roads[i];
        if (r->src == src && r->dest == dest) {
            return r;
        }
        if (r->is_bidirectional && r->src == dest && r->dest == src) {
            return r;
        }
    }
    return NULL;
}

int graph_set_road_blocked(Graph *g, int road_id, int blocked, const char *reason) {
    if (g == NULL || road_id <= 0) {
        return 0;
    }
    for (int i = 0; i < g->num_roads; i++) {
        if (g->roads[i].id == road_id) {
            g->roads[i].is_blocked = blocked ? 1 : 0;
            if (blocked) {
                safe_copy(g->roads[i].block_reason,
                          (reason != NULL && reason[0] != '\0') ? reason : "Road closed",
                          MAX_REASON_LEN);
            } else {
                g->roads[i].block_reason[0] = '\0';
            }
            sync_adj_blocked_state(g, road_id, blocked);
            return 1;
        }
    }
    return 0;
}

int graph_set_edge_blocked(Graph *g, int src, int dest, int blocked, const char *reason) {
    const Road *r = graph_find_road_between(g, src, dest);
    if (r == NULL) {
        return 0;
    }
    return graph_set_road_blocked(g, r->id, blocked, reason);
}

void graph_count_road_status(const Graph *g, int *available_count, int *blocked_count) {
    int avail = 0;
    int blocked = 0;
    if (g != NULL) {
        for (int i = 0; i < g->num_roads; i++) {
            if (g->roads[i].is_blocked) {
                blocked++;
            } else {
                avail++;
            }
        }
    }
    if (available_count != NULL) {
        *available_count = avail;
    }
    if (blocked_count != NULL) {
        *blocked_count = blocked;
    }
}

void graph_print_intersections(const Graph *g) {
    if (g == NULL) {
        return;
    }
    printf("\n=== City Intersections (%d) ===\n", g->num_intersections);
    printf("%-4s | %-26s | %-6s | %-8s\n", "ID", "Name", "Signal", "Hospital");
    printf("-----+----------------------------+--------+---------\n");
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        if (g->intersections[i].active) {
            printf("%-4d | %-26s | %-6s | %-8s\n",
                   g->intersections[i].id,
                   g->intersections[i].name,
                   g->intersections[i].has_signal ? "YES" : "NO",
                   g->intersections[i].is_hospital ? "YES" : "NO");
        }
    }
}

void graph_print_roads(const Graph *g) {
    if (g == NULL) {
        return;
    }
    int avail = 0;
    int blocked = 0;
    graph_count_road_status(g, &avail, &blocked);

    printf("\n=== City Road Network (%d Roads: %d Open, %d Blocked) ===\n",
           g->num_roads, avail, blocked);
    printf("%-4s | %-22s | %-11s | %-7s | %-6s | %-8s | %s\n",
           "ID", "Road Name", "Endpoints", "Dist", "Time", "Status", "Reason");
    printf("-----+------------------------+-------------+---------+--------+----------+-----------------\n");
    for (int i = 0; i < g->num_roads; i++) {
        const Road *r = &g->roads[i];
        printf("%-4d | %-22s | %2d %s %-2d   | %5.2fkm | %4ds  | %-8s | %s\n",
               r->id,
               r->name,
               r->src,
               r->is_bidirectional ? "<->" : " ->",
               r->dest,
               r->distance_km,
               r->travel_time_sec,
               r->is_blocked ? "BLOCKED" : "OPEN",
               r->is_blocked ? r->block_reason : "-");
    }
}

void graph_print_adj_list(const Graph *g) {
    if (g == NULL) {
        return;
    }
    printf("\n=== Adjacency List Representation ===\n");
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        if (!g->intersections[i].active) {
            continue;
        }
        printf("[%2d] %-24s -> ", i, g->intersections[i].name);
        AdjNode *curr = g->adj_list[i];
        if (curr == NULL) {
            printf("(no outgoing roads)");
        }
        while (curr != NULL) {
            printf("[%d | %.1fkm | %ds | %s]",
                   curr->dest,
                   curr->distance_km,
                   curr->travel_time_sec,
                   curr->is_blocked ? "BLOCKED" : "OPEN");
            if (curr->next != NULL) {
                printf(" -> ");
            }
            curr = curr->next;
        }
        printf("\n");
    }
}

void graph_load_sample_city(Graph *g) {
    if (g == NULL) {
        return;
    }
    graph_clear(g);

    /* 18 Intersections: 13 Traffic Signals, 3 Hospitals */
    graph_add_intersection(g, 0,  "Central Square",         1, 0, 200, 500);
    graph_add_intersection(g, 1,  "North Station",          1, 0, 220, 260);
    graph_add_intersection(g, 2,  "University Gate",        0, 0, 380, 150);
    graph_add_intersection(g, 3,  "Civic Center",           1, 0, 400, 420);
    graph_add_intersection(g, 4,  "Old Market",             1, 0, 350, 680);
    graph_add_intersection(g, 5,  "City General Hospital",  1, 1, 560, 220);
    graph_add_intersection(g, 6,  "Tech Park Gate",         1, 0, 560, 480);
    graph_add_intersection(g, 7,  "Stadium Cross",          0, 0, 520, 760);
    graph_add_intersection(g, 8,  "River Bridge East",      1, 0, 720, 360);
    graph_add_intersection(g, 9,  "Botanical Garden",       0, 0, 720, 140);
    graph_add_intersection(g, 10, "Ring Road North",        1, 0, 840, 220);
    graph_add_intersection(g, 11, "Industrial Hub",         1, 0, 740, 620);
    graph_add_intersection(g, 12, "St. Jude Trauma Center", 1, 1, 880, 460);
    graph_add_intersection(g, 13, "Airport Express Way",    0, 0, 920, 720);
    graph_add_intersection(g, 14, "South Market",           1, 0, 600, 880);
    graph_add_intersection(g, 15, "Harbor View",            0, 0, 240, 860);
    graph_add_intersection(g, 16, "West End Plaza",         1, 0, 100, 680);
    graph_add_intersection(g, 17, "Metro Heart Institute",  1, 1, 120, 360);

    /* 30 Bidirectional Roads with realistic distances (km) and travel times (sec) */
    graph_add_road(g, 1,  0,  1,  "Station Road",        1.4, 110, 1);
    graph_add_road(g, 2,  0,  3,  "Central Avenue",      1.2,  95, 1);
    graph_add_road(g, 3,  0,  4,  "Market Boulevard",    1.5, 130, 1);
    graph_add_road(g, 4,  0,  17, "Metro Express",       1.1,  80, 1);
    graph_add_road(g, 5,  1,  2,  "Campus Way",          1.3,  90, 1);
    graph_add_road(g, 6,  1,  17, "Hospital Bypass",     1.2,  85, 1);
    graph_add_road(g, 7,  2,  5,  "General Care Road",   1.5, 105, 1);
    graph_add_road(g, 8,  2,  9,  "Garden Lane",         2.2, 150, 1);
    graph_add_road(g, 9,  3,  5,  "Civic Hospital Rd",   1.7, 140, 1);
    graph_add_road(g, 10, 3,  6,  "Tech Corridor",       1.1,  85, 1);
    graph_add_road(g, 11, 3,  4,  "Heritage Street",     1.8, 160, 1);
    graph_add_road(g, 12, 4,  7,  "Stadium Road",        1.4, 115, 1);
    graph_add_road(g, 13, 4,  16, "Old Town Road",       1.7, 135, 1);
    graph_add_road(g, 14, 5,  6,  "Medical Link",        1.9, 155, 1);
    graph_add_road(g, 15, 5,  8,  "East Bridge Road",    1.6, 120, 1);
    graph_add_road(g, 16, 5,  9,  "Botanical Highway",   1.2,  90, 1);
    graph_add_road(g, 17, 6,  8,  "Riverfront Drive",    1.4, 105, 1);
    graph_add_road(g, 18, 6,  11, "Industry Avenue",     1.6, 125, 1);
    graph_add_road(g, 19, 7,  11, "East Stadium Road",   2.2, 240, 1);
    graph_add_road(g, 20, 7,  14, "South Ring Road",     1.1,  85, 1);
    graph_add_road(g, 21, 8,  10, "North Ring Link",     1.4, 100, 1);
    graph_add_road(g, 22, 8,  12, "Trauma Express",      1.3,  90, 1);
    graph_add_road(g, 23, 9,  10, "Outer Ring North",    1.0,  75, 1);
    graph_add_road(g, 24, 10, 12, "Emergency Parkway",   1.7, 115, 1);
    graph_add_road(g, 25, 11, 12, "Industrial Trauma",   1.5, 110, 1);
    graph_add_road(g, 26, 11, 13, "Airport Link Road",   1.6, 115, 1);
    graph_add_road(g, 27, 13, 14, "South Express Way",   2.1, 150, 1);
    graph_add_road(g, 28, 14, 15, "Coastal Highway",     2.3, 165, 1);
    graph_add_road(g, 29, 15, 16, "West Coast Road",     1.4, 105, 1);
    graph_add_road(g, 30, 16, 17, "West Medical Link",   2.0, 145, 1);
}
