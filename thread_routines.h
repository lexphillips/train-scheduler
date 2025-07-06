/**
 * @file thread_routines.h
 * @brief Thread function declarations for train simulation.
 *
 * Defines thread arguments and routines for clock management,
 * long-term scheduling (LTS), short-term scheduling (STS),
 * and individual train behavior. Supports synchronization and
 * multithreaded coordination of train operations.
 */

#ifndef THREAD_ROUTINES_H
#define THREAD_ROUTINES_H

#include "train.h"
#include "queue.h"

/**
 * @struct scheduler_thread_args_t
 * @brief Arguments passed to LTS and STS scheduler threads.
 *
 * Contains shared simulation components including the list of trains,
 * directional queues, and the simulation clock reference.
 */
typedef struct {
    train_list_t *train_list;   /**< Array of train structs */
    queues_t *queues;           /**< Struct containing East/Westbound queues */
    train_clock_t *clock;       /**< Shared simulation clock reference */
} scheduler_thread_args_t;

/**
 * @struct train_thread_args_t
 * @brief Arguments passed to individual train threads.
 *
 * Contains pointers to the train and the shared clock.
 */
typedef struct {
    train_t *train;             /**< Pointer to train instance */
    train_clock_t *clock;       /**< Shared clock reference */
} train_thread_args_t;

/**
 * @brief Thread routine to increment simulation clock.
 *
 * Runs continuously, updating clock time in fixed intervals.
 *
 * @param arg Pointer to train_clock_t structure
 * @return NULL
 */
void *clock_thread_routine(void *arg);

/**
 * @brief Long-Term Scheduler routine.
 *
 * Launches individual train threads based on load times and enqueues them
 * into appropriate directional queues.
 *
 * @param arg Pointer to scheduler_thread_args_t structure
 * @return NULL
 */
void *lts_thread_routine(void *arg);

/**
 * @brief Short-Term Scheduler routine.
 *
 * Selects priority trains from queues and schedules them on the main track.
 *
 * @param arg Pointer to scheduler_thread_args_t structure
 * @return NULL
 */
void *sts_thread_routine(void *arg);

/**
 * @brief Routine for each individual train thread.
 *
 * Simulates waiting, crossing, and status signaling during track use.
 *
 * @param arg Pointer to train_thread_args_t structure
 * @return NULL
 */
void *train_thread_routine(void *arg);

/**
 * @brief Joins all train threads that were created.
 *
 * Ensures proper cleanup and synchronization after all trains have crossed.
 *
 * @param train_list Pointer to list of all train structs
 */
void join_all_trains(train_list_t *train_list);

#endif // THREAD_ROUTINES_H
