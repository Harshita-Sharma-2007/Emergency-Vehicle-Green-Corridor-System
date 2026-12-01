#include "minheap.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

/* Swap two heap nodes and keep their vertex positions synchronized in pos[] */
static void swap_nodes(MinHeap *h, int i, int j) {
    HeapNode temp = h->nodes[i];
    h->nodes[i] = h->nodes[j];
    h->nodes[j] = temp;

    h->pos[h->nodes[i].vertex] = i;
    h->pos[h->nodes[j].vertex] = j;
}

/* Restore min-heap property downwards from index idx */
static void heapify_down(MinHeap *h, int idx) {
    while (1) {
        int smallest = idx;
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;

        if (left < h->size && h->nodes[left].dist < h->nodes[smallest].dist) {
            smallest = left;
        }
        if (right < h->size && h->nodes[right].dist < h->nodes[smallest].dist) {
            smallest = right;
        }
        if (smallest == idx) {
            break;
        }
        swap_nodes(h, idx, smallest);
        idx = smallest;
    }
}

/* Restore min-heap property upwards from index idx */
static void heapify_up(MinHeap *h, int idx) {
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (h->nodes[idx].dist < h->nodes[parent].dist) {
            swap_nodes(h, idx, parent);
            idx = parent;
        } else {
            break;
        }
    }
}

MinHeap *minheap_create(int capacity) {
    MinHeap *h = (MinHeap *)malloc(sizeof(MinHeap));
    if (h == NULL) {
        fprintf(stderr, "Error: Memory allocation failed for MinHeap.\n");
        return NULL;
    }
    minheap_init(h, capacity);
    return h;
}

void minheap_init(MinHeap *h, int capacity) {
    if (h == NULL) {
        return;
    }
    if (capacity < 0 || capacity > MAX_INTERSECTIONS) {
        capacity = MAX_INTERSECTIONS;
    }
    h->size = 0;
    h->capacity = capacity;
    for (int i = 0; i < MAX_INTERSECTIONS; i++) {
        h->pos[i] = -1;
        h->nodes[i].vertex = -1;
        h->nodes[i].dist = INT_MAX;
    }
}

void minheap_destroy(MinHeap *h) {
    free(h);
}

int minheap_is_empty(const MinHeap *h) {
    return (h == NULL || h->size == 0);
}

int minheap_is_in_heap(const MinHeap *h, int vertex) {
    if (h == NULL || vertex < 0 || vertex >= MAX_INTERSECTIONS) {
        return 0;
    }
    return (h->pos[vertex] != -1);
}

int minheap_insert(MinHeap *h, int vertex, int dist) {
    if (h == NULL || vertex < 0 || vertex >= MAX_INTERSECTIONS) {
        return 0;
    }
    if (h->size >= h->capacity) {
        return 0;
    }
    if (minheap_is_in_heap(h, vertex)) {
        return minheap_decrease_key(h, vertex, dist);
    }

    int idx = h->size;
    h->nodes[idx].vertex = vertex;
    h->nodes[idx].dist = dist;
    h->pos[vertex] = idx;
    h->size++;

    heapify_up(h, idx);
    return 1;
}

int minheap_decrease_key(MinHeap *h, int vertex, int new_dist) {
    if (!minheap_is_in_heap(h, vertex)) {
        return 0;
    }
    int idx = h->pos[vertex];
    if (new_dist >= h->nodes[idx].dist) {
        return 0;
    }
    h->nodes[idx].dist = new_dist;
    heapify_up(h, idx);
    return 1;
}

HeapNode minheap_extract_min(MinHeap *h) {
    HeapNode empty_node = { -1, INT_MAX };
    if (minheap_is_empty(h)) {
        return empty_node;
    }

    HeapNode root = h->nodes[0];
    HeapNode last = h->nodes[h->size - 1];

    h->nodes[0] = last;
    h->pos[root.vertex] = -1;
    h->size--;

    if (h->size > 0) {
        h->pos[last.vertex] = 0;
        heapify_down(h, 0);
    }

    return root;
}
