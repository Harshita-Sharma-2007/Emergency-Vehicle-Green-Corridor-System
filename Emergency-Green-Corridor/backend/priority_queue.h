#ifndef PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_H

/*
 * priority_queue.h
 * ----------------
 * Manually implemented Binary Max-Heap Priority Queue for Emergency Requests.
 *
 * Concepts demonstrated:
 * - Max-Heap property: higher urgency priority is extracted first.
 * - Deterministic FIFO tie-breaking: among equal priorities, earlier
 *   requests (lower sequence number) are dispatched first.
 */

#define MAX_PQ_CAPACITY 64

typedef struct PQNode {
    int request_id;          /* ID of the emergency request */
    int priority;            /* Urgency level (4=CRITICAL .. 1=LOW) */
    unsigned long sequence;  /* Monotonic arrival counter for FIFO tie-break */
} PQNode;

typedef struct PriorityQueue {
    PQNode nodes[MAX_PQ_CAPACITY];
    int size;
    unsigned long next_sequence;
} PriorityQueue;

/* Lifecycle */
void pq_init(PriorityQueue *pq);

/* Queries */
int pq_is_empty(const PriorityQueue *pq);
int pq_is_full(const PriorityQueue *pq);
int pq_size(const PriorityQueue *pq);

/* Heap operations */
int pq_push(PriorityQueue *pq, int request_id, int priority);
int pq_pop(PriorityQueue *pq, PQNode *out_node);
int pq_peek(const PriorityQueue *pq, PQNode *out_node);

/* Copy elements sorted in dispatch order without mutating the queue */
int pq_get_sorted_snapshot(const PriorityQueue *pq, PQNode out_nodes[], int max_items);

#endif /* PRIORITY_QUEUE_H */
