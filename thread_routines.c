
#include <pthread.h>
#include <stdlib.h>
#include "thread_routines.h"
#include "train.h"
#include "queue.h"
#include "utils.h"

void *clock_thread_routine(void *arg) {
    train_clock_t *clock = (train_clock_t*)arg;
    while (1) {
        sleep_ms(10);
        pthread_mutex_lock(&clock->mutex);
        clock->time++;
        // safe_fprintf(stderr, "clock: %d\n", clock->time);
        pthread_mutex_unlock(&clock->mutex);
    }
    return NULL;
}


void *lts_thread_routine(void *arg) {
    routine_args_t *args = (routine_args_t*)arg;
    train_list_t *train_list = args->train_list;
    queues_t *queues = args->queues;
    train_clock_t *clock = args->clock;
    
    int trains_loaded = 0;
    // int last_time = 0;

    while (trains_loaded < train_list->count) {
        // pthread_mutex_lock(&clock->mutex);
        // if(clock->time >= last_time + 1) {
        //     safe_fprintf(stderr, "LTS time: %d\n", clock->time);
        //     last_time = clock->time;
        // }
        // pthread_mutex_unlock(&clock->mutex);

        for (int i = 0; i < train_list->count; i++) {
            train_t *train = &train_list->trains[i];
            
            pthread_mutex_lock(&clock->mutex);
            long current_time = clock->time;
            // safe_fprintf(stderr, "lts %d\n", current_time);
            pthread_mutex_unlock(&clock->mutex);

            pthread_mutex_lock(&train->mutex);                      // TODO: lock train mutex
            if (!train->is_threaded && current_time >= train->load_time) {
                train->is_threaded = true;
                int status = pthread_create(&train->thread, NULL, train_thread_routine, train);
                if(status != 0) {                                   // TODO: error handle thread creation
                    perror("pthread_create train");
                    exit(1);
                }
                char buffer[100];
                pthread_mutex_lock(&clock->mutex);
                format_time(buffer, sizeof(buffer), clock->time);
                pthread_mutex_unlock(&clock->mutex);
                safe_fprintf(stdout, 
                            "%s Train %2d is ready to go %4s\n", 
                            buffer, train->id, train->heading == WEST ? "West" : "East");

                pthread_mutex_lock(&queues->access_mutex);          // TODO: lock shared queue mutex
                
                if (train->heading == WEST)
                    status = enqueue(&queues->westbound, train);
                else
                    status = enqueue(&queues->eastbound, train);

                
                if(status == 0) {
                    pthread_mutex_lock(&queues->status_mutex);
                    queues->has_trains = true;
                    pthread_mutex_unlock(&queues->status_mutex);
                    pthread_cond_signal(&queues->loaded_cond);      // TODO: signal sts that trains available.
                }             
                pthread_mutex_unlock(&queues->access_mutex);        // TODO: unlock shared queue mutex
                trains_loaded++;
            }
            pthread_mutex_unlock(&train->mutex);                    // unlock train mutex
        }
        // sleep_ms(10);
    }
    return NULL;
}


void *sts_thread_routine(void *arg) {
    routine_args_t *args = (routine_args_t*)arg;
    train_list_t *train_list = args->train_list;
    queues_t *queues = args->queues;
    train_clock_t *clock = args->clock;

    int trains_completed = 0;

    while (trains_completed < train_list->count) {
        // Wait until LTS has signaled that at least one train is loaded.
        pthread_mutex_lock(&queues->status_mutex);      // TODO: lock queues status mutex;
        while(!queues->has_trains) {                    // TODO: wait until lts signals trains available, validate signal
            pthread_cond_wait(&queues->loaded_cond, &queues->status_mutex);
        }
        
        // Select next priority train to schedule on main track
        pthread_mutex_lock(&queues->access_mutex);        // TODO: lock shared queue mutex;
        train_t *train = get_priority(queues);
        if (!train) {
            safe_fprintf(stderr, "STS: get_priority() returned NULL.\n");
        }

        if(are_empty(queues)) queues->has_trains = false;

        pthread_mutex_unlock(&queues->access_mutex);        // TODO: unlock shared queue mutex;
        pthread_mutex_unlock(&queues->status_mutex);      // TODO: unlock queues status mutex;

        if (train) {
            pthread_mutex_lock(&train->mutex);     // TODO: lock train mutex
            train->is_scheduled = 1;
            pthread_cond_signal(&train->cond);
            
            char buffer[100];
            pthread_mutex_lock(&clock->mutex);
            format_time(buffer, sizeof(buffer), clock->time);
            pthread_mutex_unlock(&clock->mutex);
            safe_fprintf(stdout, 
                        "%s Train %2d is ON the main track going %4s\n", 
                        buffer, train->id, train->heading == WEST ? "West" : "East");

            // Wait until train has signaled it has crossed
            while(!train->has_crossed) {           // TODO: wait until train signals completion, validate signal
                pthread_cond_wait(&train->cond, &train->mutex);
            }
            // Wait until current tick >= start + crossing_time
            while (1) {
                pthread_mutex_lock(&clock->mutex);
                if (clock->time >= train->load_time + train->crossing_time) {
                    pthread_mutex_unlock(&clock->mutex);
                    break;
                }
                pthread_mutex_unlock(&clock->mutex);
                sleep_ms(1); 
            }
            
            pthread_mutex_lock(&clock->mutex);
            format_time(buffer, sizeof(buffer), clock->time);
            // int time = clock->time;
            pthread_mutex_unlock(&clock->mutex);
            safe_fprintf(stdout, 
                        "%s Train %2d is OFF the main track after going %4s\n", 
                        buffer, train->id, train->heading == WEST ? "West" : "East");

            pthread_mutex_unlock(&train->mutex);     // TODO: unlock train mutex
            trains_completed++;      
        } 
    }
    return NULL;
}

void *train_thread_routine(void *arg) {
    train_t *train = (train_t *) arg;
    pthread_mutex_lock(&train->mutex);                  // TODO: lock train mutex
    while(!train->is_scheduled) {
        pthread_cond_wait(&train->cond, &train->mutex);  // TODO: cond_wait: OS blocks thread, waits for cond
    }
    pthread_mutex_unlock(&train->mutex); 
    // safe_fprintf(stderr, "Train %d crossing for %d ticks\n", train->id, train->crossing_time);
    sleep_ms(train->crossing_time * 10);                     // TODO: else: simulate crossing, sleep for crossing_time
    // safe_fprintf(stderr, "Train %d crossing for %d ticks\n", train->id, train->crossing_time);
    pthread_mutex_lock(&train->mutex);
    train->has_crossed = true;
    pthread_cond_signal(&train->cond);                  // TODO: signal train completed
    pthread_mutex_unlock(&train->mutex);                // TODO: unlock train mutex
    
    return NULL;
}


void join_all_trains(train_list_t *train_list) {
    for(int i = 0; i < train_list->count; i++) {
        train_t *train = &train_list->trains[i];
        if(train->is_threaded) {
            int status = pthread_join(train->thread, NULL);
            if(status != 0) {
                safe_fprintf(stderr, "Failed to join train thread %d\n", train->id);
            }
        }
    }
}