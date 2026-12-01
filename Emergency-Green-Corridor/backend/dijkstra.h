#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include "graph.h"
#include <limits.h>

/*
 * dijkstra.h
 * ----------
 * Shortest-time pathfinding module using Dijkstra's Algorithm and MinHeap.
 *
 * Concepts demonstrated:
 * - Greedy edge relaxation over non-blocked edges weighted by travel_time_sec.
 * - Predecessor tracking for full path & road-ID reconstruction.
 * - Safe handling of invalid intersections and disconnected/blocked graphs.
 */

#define INF_TIME INT_MAX

/* Result structure shared across routing algorithms (Dijkstra & BFS) */
typedef struct RouteResult {
    int found;                        /* 1 if a valid route was found, 0 otherwise */
    int src;                          /* Source intersection ID */
    int dest;                         /* Destination intersection ID */
    int path[MAX_INTERSECTIONS];      /* Sequence of intersection IDs from src to dest */
    int road_ids[MAX_INTERSECTIONS];  /* road_ids[i] is the road from path[i] to path[i+1] */
    int path_length;                  /* Number of intersections in path[] */
    int total_time_sec;               /* Total normal travel time in seconds */
    double total_distance_km;         /* Total route distance in kilometers */
    int signal_count;                 /* Count of signalized intersections along path */
    char status_msg[128];             /* Diagnostic/result description */
} RouteResult;

/* Initialize a RouteResult to an empty/unfound state */
void route_result_init(RouteResult *result, int src, int dest);

/* Find the fastest open route from src to dest using travel_time_sec weights */
int dijkstra_find_fastest_route(const Graph *g, int src, int dest, RouteResult *result);

/* Print detailed turn-by-turn route summary to stdout */
void dijkstra_print_route(const Graph *g, const RouteResult *result);

#endif /* DIJKSTRA_H */
