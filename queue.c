#include <stdio.h>
#include <stdlib.h>
#include "queue.h"
#include "utils.h"

/**
 * @brief Adds a train to the priority queue.
 *
 * Appends a train to the heap and adjusts the structure with heapify-up.
 *
 * @param queue Pointer to the priority queue
 * @param train Train to insert
 * @return int 0 on success, -1 if queue limit is exceeded
 */
int enqueue(priority_queue_t *queue, train_t *train) {
    if(queue->size >= MAX_TRAINS) {
        safe_fprintf(stderr, "Enqueue limit: %d\n", MAX_TRAINS);
        return -1;
    }
    queue->heap[queue->size] = train;
    heapify_up(queue, queue->size);
    queue->size++;
    return 0;
}

/**
 * @brief Removes and returns the train with highest priority.
 *
 * Pops the root of the heap and reorders remaining elements with heapify-down.
 *
 * @param queue Pointer to the priority queue
 * @return train_t* Pointer to dequeued train or NULL if empty
 */
train_t *dequeue(priority_queue_t *queue) {
    if(queue->size == 0) return NULL;

    train_t *priority_train = queue->heap[0];
    queue->size--;
    if(queue->size > 0) {
        swap(&queue->heap[0], &queue->heap[queue->size]);
        heapify_down(queue, 0);
    }
    return priority_train;
}

/**
 * @brief Returns the top-priority train without removing it.
 *
 * @param queue Pointer to the priority queue
 * @return train_t* Pointer to highest-priority train or NULL if empty
 */
train_t *peek(priority_queue_t *queue) {
    if (queue->size == 0) return NULL;
    return queue->heap[0];
}

/**
 * @brief Restores heap order upwards from a given index.
 *
 * Used when a train is inserted into the heap.
 *
 * @param queue Pointer to the priority queue
 * @param i Index to begin reordering
 */
void heapify_up(priority_queue_t *queue, int i) {
    while(i > 0 && is_higher_priority(queue->heap[i], queue->heap[(i-1) / 2])) {
        int parent = (i-1) / 2;
        swap(&queue->heap[i], &queue->heap[parent]);
        i = parent;
    }
}

/**
 * @brief Restores heap order downwards from a given index.
 *
 * Used after removal of the root train.
 *
 * @param queue Pointer to the priority queue
 * @param i Index to begin reordering
 */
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

/**
 * @brief Swaps two train pointers in the heap.
 *
 * @param x Pointer to first train pointer
 * @param y Pointer to second train pointer
 */
void swap(train_t **x, train_t **y) {
    train_t *temp = *x;
    *x = *y;
    *y = temp;
}

/**
 * @brief Compares priority between two trains.
 *
 * Priority is determined first by load_time, then by lower train ID as tiebreaker.
 *
 * @param x Pointer to first train
 * @param y Pointer to second train
 * @return true if x has higher priority, false otherwise
 */
bool is_higher_priority(train_t *x, train_t *y) {
    if (x->priority > y->priority) 
        return true;
    else if(x->load_time < y->load_time) 
        return true;
    else if(x->load_time > y->load_time) 
        return false;
    else 
        return (x->id < y->id);
}

/**
 * @brief Initializes both directional queues and synchronization primitives.
 *
 * Resets queue sizes and sets up mutexes and condition variable.
 *
 * @param queues Pointer to queues_t structure
 */
void initialize_queues(queues_t *queues) {
    queues->westbound.size = 0;
    queues->eastbound.size = 0;
    queues->has_trains = 0;
    pthread_mutex_init(&queues->access_mutex, NULL);
    pthread_mutex_init(&queues->status_mutex, NULL);
    pthread_cond_init(&queues->loaded_cond, NULL);
}

/**
 * @brief Returns the next train to be scheduled based on queue states.
 *
 * Balances heading priorities and prevents starvation of eastbound trains.
 *
 * @param queues Pointer to queues_t structure
 * @return train_t* Selected train or NULL if no trains available
 */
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
    
    train_t *wb_peek = peek(westbound_queue);
    train_t *eb_peek = peek(eastbound_queue);

    if (!p_train) {
        safe_fprintf(stderr, "get_priority(): p_train is NULL.\n");
        return NULL;
    }

    if (wb_peek && p_train->id == wb_peek->id) {
        westbound_count++;
        last_direction = WEST;
        return dequeue(westbound_queue);
    } else if (eb_peek && p_train->id == eb_peek->id) {
        westbound_count = 0;
        last_direction = EAST;
        return dequeue(eastbound_queue);
    } else {
        safe_fprintf(stderr, "Error: priority train doesn't match a queue selection (id=%d)\n", p_train->id);
        return NULL;
    }
}

/**
 * @brief Checks whether both directional queues are empty.
 *
 * @param queues Pointer to queues_t structure
 * @return true if both queues are empty, false otherwise
 */
bool are_empty(queues_t *queues) {
        return (queues->westbound.size == 0 && queues->eastbound.size == 0);
}