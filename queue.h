#ifndef QUEUE_H
#define QUEUE_H

#include <pthread.h>
#include "train.h"

typedef struct {
    train_t *heap[MAX_TRAINS];      // Array of train pointers that define a min heap.
    int size;                       // Number of trains in the priority queue
} priority_queue_t;

typedef struct {
    priority_queue_t westbound;     // westbound queue
    priority_queue_t eastbound;     // eastbound queue
    pthread_mutex_t access_mutex;   // Gives access rights to both queues
    pthread_mutex_t status_mutex;   // allow status to be changed
    int has_trains;                 // status flag for trains in queue
    pthread_cond_t loaded_cond;     // condition variable for queue loaded status 
} queues_t;

// Queue Functions
int enqueue(priority_queue_t *queue, train_t *train);
train_t *dequeue(priority_queue_t *queue);
train_t *peek(priority_queue_t *queue);
void heapify_up(priority_queue_t *queue, int i);
void heapify_down(priority_queue_t *queue, int i);
void swap(train_t **x, train_t **y);
bool is_higher_priority(train_t *x, train_t *y); 

// Queue(s) Functions
void initialize_queues(queues_t *queues);
train_t *get_priority(queues_t *queues);
bool are_empty(queues_t *queues);


#endif // QUEUE_H