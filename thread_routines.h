#ifndef THREAD_ROUTINES_H
#define THREAD_ROUTINES_H

#include "train.h"
#include "queue.h"

typedef struct {
    train_list_t *train_list;   // Array of train structs
    queues_t *queues;           // Struct containing East/Westbound queues
} lts_args_t;

// Thread Routines
void *lts_thread_routine(void *arg);
void *sts_thread_routine(void *arg);
void *train_thread_routine(void *arg);

#endif // THREAD_ROUTINES_H