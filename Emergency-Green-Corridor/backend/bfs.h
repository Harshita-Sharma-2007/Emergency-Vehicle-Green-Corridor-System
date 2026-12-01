#ifndef BFS_H
#define BFS_H

#include "graph.h"
#include "dijkstra.h"

/*
 * bfs.h
 * -----
 * Breadth-First Search (BFS) & Alternate Route Exploration module.
 *
 * Concepts demonstrated:
 * - Manually implemented circular array Queue (FIFO).
 * - Unweighted shortest-path (minimum-edge / fewest-hops) traversal via BFS.
 * - Alternate route discovery by exploring detours avoiding segments
 *   of the primary route without mutating the Graph.
 */

#define MAX_ALTERNATE_ROUTES 5

/* Manual FIFO Queue for BFS vertex traversal */
typedef struct Queue {
    int items[MAX_INTERSECTIONS];
    int front;
    int rear;
    int count;
} Queue;

/* Manual Queue operations */
void queue_init(Queue *q);
int queue_is_empty(const Queue *q);
int queue_is_full(const Queue *q);
int queue_enqueue(Queue *q, int value);
int queue_dequeue(Queue *q, int *out_value);

/* BFS minimum-edge pathfinding (ignores blocked roads) */
int bfs_find_min_edge_route(const Graph *g, int src, int dest, RouteResult *result);

/* BFS minimum-edge pathfinding excluding a specific road ID (const-safe detour) */
int bfs_find_route_excluding_road(const Graph *g, int src, int dest,
                                  int excluded_road_id, RouteResult *result);

/* Compare two routes for path equality (returns 1 if identical, 0 otherwise) */
int bfs_routes_are_equal(const RouteResult *a, const RouteResult *b);

/* Discover up to max_alts distinct alternate open routes from src to dest */
int bfs_find_alternate_routes(const Graph *g, int src, int dest,
                              const RouteResult *primary,
                              RouteResult alts[], int max_alts);

/* Print primary + alternate routes comparison */
void bfs_print_alternate_routes(const Graph *g, const RouteResult alts[], int alt_count);

#endif /* BFS_H */
