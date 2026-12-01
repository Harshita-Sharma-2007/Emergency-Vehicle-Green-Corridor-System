#include "dijkstra.h"
#include "minheap.h"
#include <stdio.h>
#include <string.h>

static void set_status_msg(RouteResult *result, const char *msg) {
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

void route_result_init(RouteResult *result, int src, int dest) {
    if (result == NULL) {
        return;
    }
    result->found = 0;
    result->src = src;
    result->dest = dest;
    result->path_length = 0;
    result->total_time_sec = 0;
    result->total_distance_km = 0.0;
    result->signal_count = 0;
    result->status_msg[0] = '\0';
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        result->path[i] = -1;
        result->road_ids[i] = 0;
    }
}

int dijkstra_find_fastest_route(const Graph *g, int src, int dest, RouteResult *result) {
    if (result == NULL) {
        return 0;
    }
    route_result_init(result, src, dest);

    if (g == NULL || !graph_is_valid_intersection(g, src) ||
        !graph_is_valid_intersection(g, dest)) {
        set_status_msg(result, "Invalid source or destination intersection.");
        return 0;
    }

    if (src == dest) {
        result->found = 1;
        result->path[0] = src;
        result->path_length = 1;
        result->signal_count = g->intersections[src].has_signal ? 1 : 0;
        set_status_msg(result, "Source and destination are identical.");
        return 1;
    }

    int dist[MAX_INTERSECTIONS];
    int parent[MAX_INTERSECTIONS];
    int parent_road[MAX_INTERSECTIONS];
    double parent_dist_km[MAX_INTERSECTIONS];

    MinHeap *heap = minheap_create(MAX_INTERSECTIONS);
    if (heap == NULL) {
        set_status_msg(result, "Memory allocation error while initializing MinHeap.");
        return 0;
    }

    /* Initialize distances and insert all active vertices into the MinHeap */
    for (int v = 0; v < MAX_INTERSECTIONS; v++) {
        dist[v] = INF_TIME;
        parent[v] = -1;
        parent_road[v] = 0;
        parent_dist_km[v] = 0.0;
        if (g->intersections[v].active) {
            minheap_insert(heap, v, (v == src) ? 0 : INF_TIME);
        }
    }
    dist[src] = 0;

    while (!minheap_is_empty(heap)) {
        HeapNode min_node = minheap_extract_min(heap);
        int u = min_node.vertex;

        /* Remaining vertices are unreachable from src */
        if (dist[u] == INF_TIME) {
            break;
        }
        /* Early exit once destination's shortest travel time is finalized */
        if (u == dest) {
            break;
        }

        AdjNode *edge = g->adj_list[u];
        while (edge != NULL) {
            /* Skip dynamically blocked roads */
            if (!edge->is_blocked) {
                int v = edge->dest;
                if (minheap_is_in_heap(heap, v) && dist[u] != INF_TIME) {
                    int candidate_time = dist[u] + edge->travel_time_sec;
                    if (candidate_time < dist[v]) {
                        dist[v] = candidate_time;
                        parent[v] = u;
                        parent_road[v] = edge->road_id;
                        parent_dist_km[v] = edge->distance_km;
                        minheap_decrease_key(heap, v, candidate_time);
                    }
                }
            }
            edge = edge->next;
        }
    }

    minheap_destroy(heap);

    if (dist[dest] == INF_TIME) {
        set_status_msg(result, "No available route: destination is unreachable.");
        return 0;
    }

    /* Reconstruct path in reverse from dest back to src */
    int rev_path[MAX_INTERSECTIONS];
    int rev_roads[MAX_INTERSECTIONS];
    int count = 0;
    int curr = dest;

    while (curr != -1 && count < MAX_INTERSECTIONS) {
        rev_path[count] = curr;
        rev_roads[count] = parent_road[curr];
        if (parent[curr] != -1) {
            result->total_distance_km += parent_dist_km[curr];
        }
        count++;
        curr = parent[curr];
    }

    /* Reverse into forward order: src -> ... -> dest */
    result->found = 1;
    result->path_length = count;
    result->total_time_sec = dist[dest];

    for (int i = 0; i < count; i++) {
        int rev_idx = count - 1 - i;
        int intersection_id = rev_path[rev_idx];
        result->path[i] = intersection_id;
        if (g->intersections[intersection_id].has_signal) {
            result->signal_count++;
        }
        if (i < count - 1) {
            /* Edge i -> i+1 corresponds to parent_road of path[i+1] */
            result->road_ids[i] = rev_roads[count - 2 - i];
        }
    }

    set_status_msg(result, "Fastest route calculated via Dijkstra's algorithm.");
    return 1;
}

void dijkstra_print_route(const Graph *g, const RouteResult *result) {
    if (g == NULL || result == NULL) {
        return;
    }
    const Intersection *src_node = graph_get_intersection(g, result->src);
    const Intersection *dest_node = graph_get_intersection(g, result->dest);

    printf("\n=== Route Summary (%s -> %s) ===\n",
           src_node ? src_node->name : "Unknown",
           dest_node ? dest_node->name : "Unknown");

    if (!result->found) {
        printf("Status : NOT FOUND (%s)\n", result->status_msg);
        return;
    }

    printf("Status : %s\n", result->status_msg);
    printf("Stops  : %d intersections (%d road segments, %d traffic signals)\n",
           result->path_length,
           (result->path_length > 0) ? (result->path_length - 1) : 0,
           result->signal_count);
    printf("Total  : %.2f km | %d sec (%.1f min)\n",
           result->total_distance_km,
           result->total_time_sec,
           result->total_time_sec / 60.0);

    printf("Path   :\n");
    for (int i = 0; i < result->path_length; i++) {
        const Intersection *inter = graph_get_intersection(g, result->path[i]);
        printf("  (%d) [%2d] %-24s %s\n",
               i + 1,
               result->path[i],
               inter ? inter->name : "Unknown",
               (inter && inter->has_signal) ? "[SIGNAL]" : "");
        if (i < result->path_length - 1) {
            const Road *r = graph_get_road(g, result->road_ids[i]);
            if (r != NULL) {
                printf("       |-- Road #%d %-20s (%.2f km, %ds)\n",
                       r->id, r->name, r->distance_km, r->travel_time_sec);
            }
        }
    }
}
