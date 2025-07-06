/**
 * @file train.h
 * @brief Data structures and synchronization primitives for simulated trains.
 *
 * This header defines train attributes, scheduling direction, priorities, and the shared clock
 * used in a multithreaded railway system simulation. It includes synchronization primitives
 * for safe inter-thread communication.
 */

#ifndef TRAIN_H
#define TRAIN_H

#include <pthread.h>
#include <stdbool.h>

#define MAX_TRAINS 75 /**< Maximum number of trains allowed */

/**
 * @enum direction_t
 * @brief Indicates the direction a train is traveling.
 */
typedef enum {
    WEST = 0, /**< Train is traveling westbound */
    EAST = 1  /**< Train is traveling eastbound */
} direction_t;

/**
 * @enum priority_t
 * @brief Indicates the priority level of a train.
 */
typedef enum {
    LOW = 0,  /**< Low priority train */
    HIGH = 1  /**< High priority train */
} priority_t;

/**
 * @struct train_t
 * @brief Represents an individual train with synchronization and scheduling attributes.
 * 
 * @todo Refactor flags {is_scheduled, is_threaded, has_crossed} into a unified train_status_t enum.
 */
typedef struct {
    int id;                       /**< Unique train ID based on input file order */
    direction_t heading;         /**< Direction the train is headed (WEST or EAST) */
    priority_t priority;         /**< Priority level of the train (LOW or HIGH) */
    int load_time;               /**< Time required to load, in 10ms ticks */
    int crossing_time;           /**< Time required to cross the track, in 10ms ticks */
    pthread_t thread;            /**< Thread assigned to simulate train actions */
    pthread_mutex_t mutex;       /**< Mutex to protect state and condition variable access */
    pthread_cond_t cond;         /**< Condition variable for scheduling and crossing events */
    bool is_scheduled;           /**< Flag indicating if the train is scheduled to cross */
    bool is_threaded;            /**< Flag indicating if the train thread has been initialized */
    bool has_crossed;            /**< Flag indicating if the train has completed crossing */
} train_t;

/**
 * @struct train_list_t
 * @brief Represents a collection of trains.
 */
typedef struct {
    train_t trains[MAX_TRAINS];  /**< Static array of train structures */
    int count;                   /**< Number of trains currently in the list */
} train_list_t;

/**
 * @struct train_clock_t
 * @brief Shared simulation clock accessed and updated by the clock thread.
 */
typedef struct {
    long time;                   /**< Current time of the simulation (in 10ms ticks) */
    pthread_mutex_t mutex;       /**< Mutex for synchronizing access to the clock value */
} train_clock_t;

#endif // TRAIN_H
