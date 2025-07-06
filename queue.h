/**
 * @file queue.h
 * @brief Priority queue structures and synchronization for train scheduling.
 *
 * Defines heap-based priority queues, mutex-controlled access for directional queues,
 * and scheduling utilities for the short-term scheduler in a multithreaded train simulation.
 */

#ifndef QUEUE_H
#define QUEUE_H

#include <pthread.h>
#include "train.h"

/**
 * @struct priority_queue_t
 * @brief Min-heap priority queue of train pointers.
 *
 * Stores trains based on priority ordering (e.g. high priority first),
 * used for directional scheduling queues.
 */
typedef struct {
    train_t *heap[MAX_TRAINS]; /**< Array of train pointers (min-heap) */
    int size;                  /**< Number of trains currently in the queue */
} priority_queue_t;

/**
 * @struct queues_t
 * @brief Container for directional queues with synchronization.
 *
 * Includes east/westbound priority queues and synchronization flags
 * and condition variables for inter-thread communication.
 */
typedef struct {
    priority_queue_t westbound;      /**< Queue for westbound trains */
    priority_queue_t eastbound;      /**< Queue for eastbound trains */
    pthread_mutex_t access_mutex;    /**< Mutex for accessing either queue safely */
    pthread_mutex_t status_mutex;    /**< Mutex for modifying availability flag */
    int has_trains;                  /**< Flag indicating if queues have trains loaded */
    pthread_cond_t loaded_cond;      /**< Condition variable signaled when trains are loaded */
} queues_t;

//
// Queue Functions (Priority Queue Specific)
//

/**
 * @brief Adds a train to the priority queue.
 *
 * Maintains heap ordering using heapify-up.
 *
 * @param queue Pointer to priority_queue_t
 * @param train Pointer to train_t to enqueue
 * @return int 0 on success, -1 on error
 */
int enqueue(priority_queue_t *queue, train_t *train);

/**
 * @brief Removes and returns the highest-priority train.
 *
 * Rebalances heap after removal.
 *
 * @param queue Pointer to priority_queue_t
 * @return Pointer to train_t removed, or NULL if empty
 */
train_t *dequeue(priority_queue_t *queue);

/**
 * @brief Returns the highest-priority train without removing it.
 *
 * @param queue Pointer to priority_queue_t
 * @return Pointer to train_t at the top, or NULL if empty
 */
train_t *peek(priority_queue_t *queue);

/**
 * @brief Reorders the heap upwards from a given index.
 *
 * Ensures heap property is maintained after insertion.
 *
 * @param queue Pointer to priority_queue_t
 * @param i Index to begin reordering
 */
void heapify_up(priority_queue_t *queue, int i);

/**
 * @brief Reorders the heap downwards from a given index.
 *
 * Used after train removal to restore heap structure.
 *
 * @param queue Pointer to priority_queue_t
 * @param i Index to begin reordering
 */
void heapify_down(priority_queue_t *queue, int i);

/**
 * @brief Swaps two train pointers.
 *
 * Used in heap reordering operations.
 *
 * @param x Pointer to train pointer A
 * @param y Pointer to train pointer B
 */
void swap(train_t **x, train_t **y);

/**
 * @brief Compares priority of two trains.
 *
 * Determines relative ordering in heap.
 *
 * @param x Pointer to train A
 * @param y Pointer to train B
 * @return true if x has higher priority than y, false otherwise
 */
bool is_higher_priority(train_t *x, train_t *y);

//
// Queue Utilities (Combined Queues)
//

/**
 * @brief Initializes east/westbound queues and synchronization primitives.
 *
 * @param queues Pointer to queues_t structure to initialize
 */
void initialize_queues(queues_t *queues);

/**
 * @brief Selects the next priority train from either directional queue.
 *
 * Used by STS to determine next train to schedule.
 *
 * @param queues Pointer to queues_t structure
 * @return Pointer to train_t selected, or NULL if both queues are empty
 */
train_t *get_priority(queues_t *queues);

/**
 * @brief Checks if both east and west queues are empty.
 *
 * @param queues Pointer to queues_t
 * @return true if both queues are empty, false otherwise
 */
bool are_empty(queues_t *queues);

#endif // QUEUE_H
