#include "bfs.h"
#include <stdio.h>
#include <string.h>

static void set_bfs_msg(RouteResult *result, const char *msg) {
    if (result == NULL) {
        return;
    }
    if (msg == NULL) {
        result->status_msg[0] = '\0';
        return;
    }
    strncpy(result->status_msg, msg, sizeof(result->status_msg) - 1);
    result->status_msg[sizeof(result->status_msg) - 1] = '\0';
}

/* ---------- Manual Circular Array Queue ---------- */

void queue_init(Queue *q) {
    if (q == NULL) {
        return;
    }
    q->front = 0;
    q->rear = 0;
    q->count = 0;
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        q->items[i] = -1;
    }
}

int queue_is_empty(const Queue *q) {
    return (q == NULL || q->count == 0);
}

int queue_is_full(const Queue *q) {
    return (q != NULL && q->count >= MAX_INTERSECTIONS);
}

int queue_enqueue(Queue *q, int value) {
    if (q == NULL || queue_is_full(q)) {
        return 0;
    }
    q->items[q->rear] = value;
    q->rear = (q->rear + 1) % MAX_INTERSECTIONS;
    q->count++;
    return 1;
}

int queue_dequeue(Queue *q, int *out_value) {
    if (q == NULL || queue_is_empty(q)) {
        return 0;
    }
    if (out_value != NULL) {
        *out_value = q->items[q->front];
    }
    q->front = (q->front + 1) % MAX_INTERSECTIONS;
    q->count--;
    return 1;
}

/* ---------- BFS Pathfinding ---------- */

int bfs_find_route_excluding_road(const Graph *g, int src, int dest,
                                  int excluded_road_id, RouteResult *result) {
    if (result == NULL) {
        return 0;
    }
    route_result_init(result, src, dest);

    if (g == NULL || !graph_is_valid_intersection(g, src) ||
        !graph_is_valid_intersection(g, dest)) {
        set_bfs_msg(result, "Invalid source or destination intersection.");
        return 0;
    }

    if (src == dest) {
        result->found = 1;
        result->path[0] = src;
        result->path_length = 1;
        result->signal_count = g->intersections[src].has_signal ? 1 : 0;
        set_bfs_msg(result, "Source and destination are identical.");
        return 1;
    }

    int visited[MAX_INTERSECTIONS];
    int parent[MAX_INTERSECTIONS];
    int parent_road[MAX_INTERSECTIONS];
    int parent_time[MAX_INTERSECTIONS];
    double parent_dist_km[MAX_INTERSECTIONS];

    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        visited[i] = 0;
        parent[i] = -1;
        parent_road[i] = 0;
        parent_time[i] = 0;
        parent_dist_km[i] = 0.0;
    }

    Queue q;
    queue_init(&q);

    visited[src] = 1;
    queue_enqueue(&q, src);

    int reached = 0;
    while (!queue_is_empty(&q)) {
        int u = -1;
        queue_dequeue(&q, &u);

        if (u == dest) {
            reached = 1;
            break;
        }

        AdjNode *edge = g->adj_list[u];
        while (edge != NULL) {
            if (!edge->is_blocked && edge->road_id != excluded_road_id) {
                int v = edge->dest;
                if (!visited[v] && graph_is_valid_intersection(g, v)) {
                    visited[v] = 1;
                    parent[v] = u;
                    parent_road[v] = edge->road_id;
                    parent_time[v] = edge->travel_time_sec;
                    parent_dist_km[v] = edge->distance_km;
                    queue_enqueue(&q, v);
                }
            }
            edge = edge->next;
        }
    }

    if (!reached) {
        set_bfs_msg(result, "No available route found via BFS.");
        return 0;
    }

    /* Reconstruct minimum-edge path backwards from dest to src */
    int rev_path[MAX_INTERSECTIONS];
    int rev_roads[MAX_INTERSECTIONS];
    int count = 0;
    int curr = dest;

    while (curr != -1 && count < MAX_INTERSECTIONS) {
        rev_path[count] = curr;
        rev_roads[count] = parent_road[curr];
        if (parent[curr] != -1) {
            result->total_time_sec += parent_time[curr];
            result->total_distance_km += parent_dist_km[curr];
        }
        count++;
        curr = parent[curr];
    }

    result->found = 1;
    result->path_length = count;
    for (int i = 0; i < count; i++) {
        int rev_idx = count - 1 - i;
        int intersection_id = rev_path[rev_idx];
        result->path[i] = intersection_id;
        if (g->intersections[intersection_id].has_signal) {
            result->signal_count++;
        }
        if (i < count - 1) {
            result->road_ids[i] = rev_roads[count - 2 - i];
        }
    }

    set_bfs_msg(result, "Minimum-edge route calculated via BFS.");
    return 1;
}

int bfs_find_min_edge_route(const Graph *g, int src, int dest, RouteResult *result) {
    return bfs_find_route_excluding_road(g, src, dest, -1, result);
}

int bfs_routes_are_equal(const RouteResult *a, const RouteResult *b) {
    if (a == NULL || b == NULL) {
        return 0;
    }
    if (!a->found || !b->found) {
        return 0;
    }
    if (a->path_length != b->path_length) {
        return 0;
    }
    for (int i = 0; i < a->path_length; i++) {
        if (a->path[i] != b->path[i]) {
            return 0;
        }
    }
    return 1;
}

/* Insert candidate route into alts[] if found and distinct from primary and existing alts */
static void add_unique_alternate(const RouteResult *candidate,
                                 const RouteResult *primary,
                                 RouteResult alts[], int *alt_count, int max_alts) {
    if (candidate == NULL || !candidate->found || *alt_count >= max_alts) {
        return;
    }
    if (primary != NULL && primary->found && bfs_routes_are_equal(candidate, primary)) {
        return;
    }
    for (int i = 0; i < *alt_count; i++) {
        if (bfs_routes_are_equal(candidate, &alts[i])) {
            return;
        }
    }
    alts[*alt_count] = *candidate;
    (*alt_count)++;
}

int bfs_find_alternate_routes(const Graph *g, int src, int dest,
                              const RouteResult *primary,
                              RouteResult alts[], int max_alts) {
    if (g == NULL || alts == NULL || max_alts <= 0) {
        return 0;
    }
    if (!graph_is_valid_intersection(g, src) || !graph_is_valid_intersection(g, dest) ||
        src == dest) {
        return 0;
    }

    int alt_count = 0;
    RouteResult candidate;

    /* 1. Try unconstrained BFS minimum-edge path first */
    if (bfs_find_min_edge_route(g, src, dest, &candidate)) {
        add_unique_alternate(&candidate, primary, alts, &alt_count, max_alts);
    }

    /* 2. Explore detours by avoiding each road segment of the primary route */
    if (primary != NULL && primary->found && primary->path_length > 1) {
        for (int i = 0; i < primary->path_length - 1 && alt_count < max_alts; i++) {
            int excluded_road = primary->road_ids[i];
            if (bfs_find_route_excluding_road(g, src, dest, excluded_road, &candidate)) {
                set_bfs_msg(&candidate, "Alternate detour route found via BFS.");
                add_unique_alternate(&candidate, primary, alts, &alt_count, max_alts);
            }
        }
    }

    /* 3. Sort discovered alternate routes by estimated travel time (fastest first) */
    for (int i = 0; i < alt_count - 1; i++) {
        for (int j = i + 1; j < alt_count; j++) {
            if (alts[j].total_time_sec < alts[i].total_time_sec) {
                RouteResult tmp = alts[i];
                alts[i] = alts[j];
                alts[j] = tmp;
            }
        }
    }

    return alt_count;
}

void bfs_print_alternate_routes(const Graph *g, const RouteResult alts[], int alt_count) {
    if (g == NULL) {
        return;
    }
    printf("\n=== Alternate Routes Found: %d ===\n", alt_count);
    if (alt_count == 0) {
        printf("  No alternate routes available.\n");
        return;
    }

    for (int a = 0; a < alt_count; a++) {
        const RouteResult *r = &alts[a];
        printf("\n[Alternate #%d] %.2f km | %d sec (%.1f min) | %d hops | %d signals\n  Path: ",
               a + 1,
               r->total_distance_km,
               r->total_time_sec,
               r->total_time_sec / 60.0,
               (r->path_length > 0) ? (r->path_length - 1) : 0,
               r->signal_count);
        for (int i = 0; i < r->path_length; i++) {
            const Intersection *inter = graph_get_intersection(g, r->path[i]);
            printf("%s(%d)", inter ? inter->name : "?", r->path[i]);
            if (i < r->path_length - 1) {
                printf(" -> ");
            }
        }
        printf("\n");
    }
}
