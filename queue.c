#include <stdio.h>
#include <stdlib.h>
#include "queue.h"


void enqueue(priority_queue_t *queue, train_t *train) {
    if(queue->size >= MAX_TRAINS) {
        fprintf(stderr, "Enqueue limit: %d\n", MAX_TRAINS);
        exit(1);
    }
    queue->heap[queue->size] = train;
    heapify_up(queue, queue->size);
    queue->size++;
}


train_t *dequeue(priority_queue_t *queue) {
    if(queue->size == 0) return NULL;

    train_t *priority_train = queue->heap[0];
    queue->size--;
    if(queue->size > 0) {
        swap(&queue->heap[0], &queue->heap[queue->size]);
        heapify_down(queue, 0);
    }
    return queue->size > 0 ? priority_train : NULL;
}


train_t *peek(priority_queue_t *queue) {
    return queue->heap[0];
}

void heapify_up(priority_queue_t *queue, int i) {
    while(i > 0 && is_higher_priority(queue->heap[i], queue->heap[(i-1) / 2])) {
        int parent = (i-1) / 2;
        swap(&queue->heap[i], &queue->heap[parent]);
        i = parent;
    }
}


void heapify_down(priority_queue_t *queue, int i) {
    while(1) {
        int left = 2*i + 1;
        int right = 2*i + 2;

        if(left >= queue->size) break;

        int child = left;
        if(right < queue->size && is_higher_priority(queue->heap[right], queue->heap[left])) {
            child = right;
        }

        if(is_higher_priority(queue->heap[child], queue->heap[i])) {
            swap(&queue->heap[i], &queue->heap[child]);
            i = child;
        }else {
            break;
        }
    }
}


void swap(train_t **x, train_t **y) {
    train_t *temp = *x;
    *x = *y;
    *y = temp;
}


bool is_higher_priority(train_t *x, train_t *y) {
    if(x->load_time < y->load_time) 
        return true;
    else if(x->load_time > y->load_time) 
        return false;
    else 
        return (x->id < y->id);
}


void initialize_queues(queues_t *queues) {
    queues->westbound.size = 0;
    queues->eastbound.size = 0;
    queues->has_trains = 0;
    pthread_mutex_init(&queues->access_mutex, NULL);
    pthread_mutex_init(&queues->status_mutex, NULL);
    pthread_cond_init(&queues->loaded_cond, NULL);
}


train_t *get_priority(queues_t *queues) {
    // Static variables: Only STS thread accesses -> thread safe
    static direction_t last_direction = EAST; // Initial direction -> westbound priority
    static int westbound_count = 0;
    
    priority_queue_t *westbound_queue = &queues->westbound;
    priority_queue_t *eastbound_queue = &queues->eastbound;
    train_t *wb_train = (westbound_queue->size > 0) ? peek(westbound_queue) : NULL;
    train_t *eb_train = (eastbound_queue->size > 0) ? peek(eastbound_queue) : NULL;
    train_t *p_train = NULL; // priority train
    
    // No trains available
    if(!wb_train && !eb_train)
        return NULL;

    // Avoid Eastbound starvation
    if(westbound_count >= 2) {
        westbound_count = 0; 
        p_train = (eastbound_queue->size > 0) ? eb_train : wb_train;  
    } else {
        // Case 1: one train avaiable
        if(wb_train && !eb_train) p_train = wb_train;
        else if(!wb_train && eb_train) p_train = eb_train;

        // Case 2: Both trains available - different priorities
        else if(wb_train && eb_train) {
            if(wb_train->priority == HIGH && eb_train->priority == LOW) 
                p_train = wb_train;
            else if(wb_train->priority == LOW && eb_train->priority == HIGH) 
                p_train = eb_train;

            // Case 3: Same Priorities - tie breaker with opposite to last heading.
            else p_train = (last_direction == WEST) ? eb_train : wb_train;
        }
    }
    
    if(p_train->id == peek(westbound_queue)->id) {
        westbound_count++;
        last_direction = WEST;
        return dequeue(westbound_queue);
    }else if(p_train->id == peek(eastbound_queue)->id) {
        westbound_count = 0;
        last_direction = EAST;
        return dequeue(eastbound_queue);
    } else {
        fprintf(stderr, "Error: priority train doesn't match a queue selection\n");
        return NULL;
    }
}