#ifndef MINHEAP_H
#define MINHEAP_H

#include "graph.h"

/*
 * minheap.h
 * ---------
 * Manually implemented Indexed Binary Min Heap (Priority Queue) for Dijkstra's algorithm.
 *
 * Concepts demonstrated:
 * - Array-based complete binary tree where parent(i) = (i - 1) / 2,
 *   left(i) = 2 * i + 1, right(i) = 2 * i + 2.
 * - Auxiliary position map `pos[vertex]` enables O(log V) decrease-key updates
 *   and O(1) membership checks without inserting duplicate vertices.
 */

typedef struct HeapNode {
    int vertex;   /* Intersection ID */
    int dist;     /* Current shortest travel time in seconds */
} HeapNode;

typedef struct MinHeap {
    int size;
    int capacity;
    int pos[MAX_INTERSECTIONS];       /* pos[v] = index in nodes[], or -1 if absent */
    HeapNode nodes[MAX_INTERSECTIONS];
} MinHeap;

/* Lifecycle */
MinHeap *minheap_create(int capacity);
void minheap_init(MinHeap *h, int capacity);
void minheap_destroy(MinHeap *h);

/* Queries */
int minheap_is_empty(const MinHeap *h);
int minheap_is_in_heap(const MinHeap *h, int vertex);

/* Operations */
int minheap_insert(MinHeap *h, int vertex, int dist);
int minheap_decrease_key(MinHeap *h, int vertex, int new_dist);
HeapNode minheap_extract_min(MinHeap *h);

#endif /* MINHEAP_H */
