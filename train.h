#ifndef TRAIN_H
#define TRAIN_H

#include <pthread.h>
#include <stdbool.h>

#define MAX_TRAINS 75

typedef enum {
    WEST = 0,
    EAST = 1
} direction_t;

typedef enum {
    LOW = 0,
    HIGH = 1
} priority_t;

typedef struct {
    int id;                 // Train ID based on input file order.
    direction_t heading;    // Direction of travel.
    priority_t priority;    // Priority level of train.
    int load_time;          // Number of 10ms ticks to load the train.
    int crossing_time;      // Number of 10ms ticks to cross the track.
    pthread_t thread;       // Thread associated with the train.
    pthread_mutex_t mutex;  // Protects the train’s condition variable and flags.
    pthread_cond_t cond;    // Condition variable signaled by STS when train is scheduled.
    bool is_scheduled;      // Flag set when train is authorized to cross.
    bool is_threaded;       // Flag set when thread has been created and train is in a queue.
    bool has_crossed;       // Flag set when train signals STS that it has crossed

} train_t;

typedef struct {
    train_t trains[MAX_TRAINS]; // Array of all train structs.
    int count;                  // Number of trains currently in the list.
} train_list_t;

typedef struct {
    long time;
    pthread_mutex_t mutex;
} train_clock_t;

#endif // TRAIN_H