#ifndef GRAPH_H
#define GRAPH_H

/*
 * graph.h
 * -------
 * Weighted Adjacency List Graph module for the Emergency Vehicle Green Corridor System.
 *
 * Concepts demonstrated:
 * - Graph represented using an array of Adjacency Lists (linked lists of AdjNode).
 * - Vertices represent city intersections (with signal & hospital flags).
 * - Edges represent roads storing physical distance (km), normal travel time (sec),
 *   and dynamic blockage status.
 */

#define MAX_INTERSECTIONS 50
#define MAX_ROADS 128
#define MAX_NAME_LEN 64
#define MAX_REASON_LEN 64

/* Adjacency list node representing one directed connection from a vertex */
typedef struct AdjNode {
    int road_id;              /* Reference ID into Graph.roads[] */
    int dest;                 /* Destination intersection ID */
    double distance_km;       /* Road segment length in kilometers */
    int travel_time_sec;      /* Normal travel time in seconds */
    int is_blocked;           /* 1 = road blocked, 0 = road open */
    struct AdjNode *next;     /* Pointer to next neighbor in adjacency list */
} AdjNode;

/* Vertex metadata representing a city intersection */
typedef struct Intersection {
    int id;
    char name[MAX_NAME_LEN];
    int has_signal;           /* 1 = traffic signal present, 0 = unsignalized */
    int is_hospital;          /* 1 = hospital located at this intersection */
    double x_coord;           /* 2D map X coordinate (0-1000) for UI layout */
    double y_coord;           /* 2D map Y coordinate (0-1000) for UI layout */
    int active;               /* 1 = intersection is registered in the graph */
} Intersection;

/* Edge metadata representing a city road */
typedef struct Road {
    int id;
    int src;
    int dest;
    char name[MAX_NAME_LEN];
    double distance_km;
    int travel_time_sec;
    int is_bidirectional;     /* 1 = two-way road, 0 = one-way road */
    int is_blocked;           /* 1 = blocked, 0 = open */
    char block_reason[MAX_REASON_LEN];
} Road;

/* Main Graph structure */
typedef struct Graph {
    int num_intersections;
    int num_roads;
    Intersection intersections[MAX_INTERSECTIONS];
    Road roads[MAX_ROADS];
    AdjNode *adj_list[MAX_INTERSECTIONS];
} Graph;

/* Lifecycle management */
Graph *graph_create(void);
void graph_init(Graph *g);
void graph_clear(Graph *g);
void graph_destroy(Graph *g);

/* Vertex and edge operations */
int graph_add_intersection(Graph *g, int id, const char *name,
                           int has_signal, int is_hospital,
                           double x_coord, double y_coord);

int graph_add_road(Graph *g, int road_id, int src, int dest,
                   const char *name, double distance_km,
                   int travel_time_sec, int is_bidirectional);

/* Query and validation helpers */
int graph_is_valid_intersection(const Graph *g, int id);
const Intersection *graph_get_intersection(const Graph *g, int id);
const Road *graph_get_road(const Graph *g, int road_id);
const Road *graph_find_road_between(const Graph *g, int src, int dest);

/* Dynamic road status updates (Phase 1 foundation for Phase 6) */
int graph_set_road_blocked(Graph *g, int road_id, int blocked, const char *reason);
int graph_set_edge_blocked(Graph *g, int src, int dest, int blocked, const char *reason);
void graph_count_road_status(const Graph *g, int *available_count, int *blocked_count);

/* Console inspection helpers */
void graph_print_intersections(const Graph *g);
void graph_print_roads(const Graph *g);
void graph_print_adj_list(const Graph *g);

/* Built-in sample city dataset (18 intersections, 27 roads, 3 hospitals, 13 signals) */
void graph_load_sample_city(Graph *g);

#endif /* GRAPH_H */
