#include "priority_queue.h"
#include <stddef.h>

/* Returns 1 if node a has strictly higher dispatch precedence than node b */
static int has_higher_precedence(const PQNode *a, const PQNode *b) {
    if (a->priority != b->priority) {
        return a->priority > b->priority;
    }
    /* Earlier arrival wins when urgency levels are equal */
    return a->sequence < b->sequence;
}

static void swap_pq_nodes(PQNode *a, PQNode *b) {
    PQNode tmp = *a;
    *a = *b;
    *b = tmp;
}

static void pq_heapify_up(PriorityQueue *pq, int idx) {
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (has_higher_precedence(&pq->nodes[idx], &pq->nodes[parent])) {
            swap_pq_nodes(&pq->nodes[idx], &pq->nodes[parent]);
            idx = parent;
        } else {
            break;
        }
    }
}

static void pq_heapify_down(PriorityQueue *pq, int idx) {
    while (1) {
        int best = idx;
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;

        if (left < pq->size && has_higher_precedence(&pq->nodes[left], &pq->nodes[best])) {
            best = left;
        }
        if (right < pq->size && has_higher_precedence(&pq->nodes[right], &pq->nodes[best])) {
            best = right;
        }
        if (best == idx) {
            break;
        }
        swap_pq_nodes(&pq->nodes[idx], &pq->nodes[best]);
        idx = best;
    }
}

void pq_init(PriorityQueue *pq) {
    if (pq == NULL) {
        return;
    }
    pq->size = 0;
    pq->next_sequence = 1;
    for (int i = 0; i < MAX_PQ_CAPACITY; i++) {
        pq->nodes[i].request_id = -1;
        pq->nodes[i].priority = 0;
        pq->nodes[i].sequence = 0;
    }
}

int pq_is_empty(const PriorityQueue *pq) {
    return (pq == NULL || pq->size == 0);
}

int pq_is_full(const PriorityQueue *pq) {
    return (pq != NULL && pq->size >= MAX_PQ_CAPACITY);
}

int pq_size(const PriorityQueue *pq) {
    return (pq != NULL) ? pq->size : 0;
}

int pq_push(PriorityQueue *pq, int request_id, int priority) {
    if (pq == NULL || pq_is_full(pq) || request_id <= 0) {
        return 0;
    }
    int idx = pq->size;
    pq->nodes[idx].request_id = request_id;
    pq->nodes[idx].priority = priority;
    pq->nodes[idx].sequence = pq->next_sequence++;
    pq->size++;

    pq_heapify_up(pq, idx);
    return 1;
}

int pq_pop(PriorityQueue *pq, PQNode *out_node) {
    if (pq == NULL || pq_is_empty(pq)) {
        return 0;
    }
    if (out_node != NULL) {
        *out_node = pq->nodes[0];
    }
    pq->size--;
    if (pq->size > 0) {
        pq->nodes[0] = pq->nodes[pq->size];
        pq_heapify_down(pq, 0);
    }
    return 1;
}

int pq_peek(const PriorityQueue *pq, PQNode *out_node) {
    if (pq == NULL || pq_is_empty(pq)) {
        return 0;
    }
    if (out_node != NULL) {
        *out_node = pq->nodes[0];
    }
    return 1;
}

int pq_get_sorted_snapshot(const PriorityQueue *pq, PQNode out_nodes[], int max_items) {
    if (pq == NULL || out_nodes == NULL || max_items <= 0 || pq->size == 0) {
        return 0;
    }
    /* Copy heap into a temporary queue and extract repeatedly to preserve order */
    PriorityQueue copy = *pq;
    int count = 0;
    while (!pq_is_empty(&copy) && count < max_items) {
        pq_pop(&copy, &out_nodes[count]);
        count++;
    }
    return count;
}
