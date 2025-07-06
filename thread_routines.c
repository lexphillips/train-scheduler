
#include <pthread.h>
#include <stdlib.h>
#include "thread_routines.h"
#include "train.h"
#include "queue.h"
#include "utils.h"


/**
 * @brief Thread routine for advancing the simulation clock.
 *
 * Advances the shared clock by one tick every 10 milliseconds, updating the
 * global time and broadcasting a signal to notify scheduler threads of tick completion.
 * This mechanism drives time-based coordination between the LTS and STS threads.
 *
 * @param arg Pointer to a train_clock_t structure used for synchronization.
 * @return NULL
 */
void *clock_thread_routine(void *arg) {
    train_clock_t *clock = (train_clock_t*)arg;
    while (clock->should_run) {
        sleep_ms(10);

        pthread_mutex_lock(&clock->mutex);
        clock->time++;
        pthread_mutex_unlock(&clock->mutex);

        pthread_mutex_lock(&clock->tick_mutex);
        clock->complete_tick = true;
        pthread_cond_broadcast(&clock->tick_cond);
        pthread_mutex_unlock(&clock->tick_mutex);
    }
    return NULL;
}

/**
 * @brief Long-Term Scheduler thread routine.
 *
 * Monitors the simulation clock and launches individual train threads
 * once their load times are met. Trains are added to appropriate queues.
 * Signals STS when at least one train becomes available.
 *
 * @param arg Pointer to scheduler_thread_args_t structure
 * @return NULL
 */
void *lts_thread_routine(void *arg) {
    scheduler_thread_args_t *args = (scheduler_thread_args_t*)arg;
    train_list_t *train_list = args->train_list;
    queues_t *queues = args->queues;
    train_clock_t *clock = args->clock;
    
    int trains_loaded = 0;

    while (trains_loaded < train_list->count) {
        for (int i = 0; i < train_list->count; i++) {
            train_t *train = &train_list->trains[i];
            
            pthread_mutex_lock(&clock->mutex);
            long current_time = clock->time;
            pthread_mutex_unlock(&clock->mutex);

            // Thread trains based on load_time
            pthread_mutex_lock(&train->mutex);                     
            if (!train->is_threaded && current_time >= train->load_time) {
                train->is_threaded = true;
                train_thread_args_t *train_args = malloc(sizeof(train_thread_args_t)); // train thread frees once pointers are copied
                train_args->train = train;
                train_args->clock = clock;
                int status = pthread_create(&train->thread, NULL, train_thread_routine, train_args);
                if(status != 0) {                                   
                    perror("pthread_create train");
                    exit(1);
                }

                // Output 'train...ready' formatted message
                char buffer[100];
                pthread_mutex_lock(&clock->mutex);
                format_time(buffer, sizeof(buffer), clock->time);
                pthread_mutex_unlock(&clock->mutex);
                safe_fprintf(stdout, 
                            "%s Train %2d is ready to go %4s\n", 
                            buffer, train->id, train->heading == WEST ? "West" : "East");

                // Add train to queue and signal STS that trains are available
                pthread_mutex_lock(&queues->access_mutex);          
                if (train->heading == WEST)
                    status = enqueue(&queues->westbound, train);
                else
                    status = enqueue(&queues->eastbound, train);
                if(status == 0) {
                    pthread_mutex_lock(&queues->status_mutex);
                    queues->has_trains = true;
                    pthread_mutex_unlock(&queues->status_mutex);
                    pthread_cond_signal(&queues->loaded_cond);
                }             
                pthread_mutex_unlock(&queues->access_mutex);

                trains_loaded++;
            }
            pthread_mutex_unlock(&train->mutex);
        }
        sleep_ms(1);
    }
    return NULL;
}

/**
 * @brief Short-Term Scheduler thread routine.
 *
 * Waits for LTS to signal train availability. Selects the highest priority train
 * and schedules it on the main track. Coordinates crossing events and formatted output.
 *
 * @param arg Pointer to scheduler_thread_args_t structure
 * @return NULL
 */
void *sts_thread_routine(void *arg) {
    scheduler_thread_args_t *args = (scheduler_thread_args_t*)arg;
    train_list_t *train_list = args->train_list;
    queues_t *queues = args->queues;
    train_clock_t *clock = args->clock;

    int trains_completed = 0;

    while (trains_completed < train_list->count) {
        // Wait until LTS has signaled that at least one train is loaded.
        pthread_mutex_lock(&queues->status_mutex);      
        while(!queues->has_trains) {                    
            pthread_cond_wait(&queues->loaded_cond, &queues->status_mutex);
        }
        
        // Wait until LTS has signaled tick completion
        pthread_mutex_lock(&clock->tick_mutex);
        while (!clock->complete_tick) {
            pthread_cond_wait(&clock->tick_cond, &clock->tick_mutex);
        }
        clock->complete_tick = false;
        pthread_mutex_unlock(&clock->tick_mutex);
        
        // Select next priority train to schedule on main track
        pthread_mutex_lock(&queues->access_mutex);        
        train_t *train = get_priority(queues);
        if (!train) {
            safe_fprintf(stderr, "STS: get_priority() returned NULL.\n");
        }
        // Check for empty queues
        if(are_empty(queues)) queues->has_trains = false;

        pthread_mutex_unlock(&queues->access_mutex);
        pthread_mutex_unlock(&queues->status_mutex);

        if (train) {
            pthread_mutex_lock(&train->mutex);     
            train->is_scheduled = 1;
            pthread_cond_signal(&train->cond);
            
            // Output train 'ON track' formatted message
            char buffer[100];
            pthread_mutex_lock(&clock->mutex);
            format_time(buffer, sizeof(buffer), clock->time);
            pthread_mutex_unlock(&clock->mutex);
            safe_fprintf(stdout, 
                        "%s Train %2d is ON the main track going %4s\n", 
                        buffer, train->id, train->heading == WEST ? "West" : "East");

            // Wait until train has signaled it has crossed
            while(!train->has_crossed) {         
                pthread_cond_wait(&train->cond, &train->mutex);
            }

            // Output train 'OFF track' formatted message          
            pthread_mutex_lock(&clock->mutex);
            format_time(buffer, sizeof(buffer), clock->time);
            pthread_mutex_unlock(&clock->mutex);
            safe_fprintf(stdout, 
                        "%s Train %2d is OFF the main track after going %4s\n", 
                        buffer, train->id, train->heading == WEST ? "West" : "East");
            pthread_mutex_unlock(&train->mutex);     

            trains_completed++;      
        } 
    }
    return NULL;
}

/**
 * @brief Individual train thread routine.
 *
 * Waits until scheduled by STS, simulates track crossing behavior,
 * and signals STS when the crossing is complete.
 *
 * @param arg Pointer to train_thread_args_t structure
 * @return NULL
 */
void *train_thread_routine(void *arg) {
    train_thread_args_t *train_args = (train_thread_args_t *)arg; 
    train_t *train = train_args->train;
    train_clock_t *clock = train_args->clock;
    free(train_args);

    // Wait until LTS schedules train and adds to respective queue.
    pthread_mutex_lock(&train->mutex);                  
    while(!train->is_scheduled) {
        pthread_cond_wait(&train->cond, &train->mutex); 
    }
    pthread_mutex_unlock(&train->mutex); 
    
    // Simulate crossing time(tenths of a second)
    sleep_ms(train->crossing_time * 10);                     
    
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

    // Train has crossed, signal STS
    pthread_mutex_lock(&train->mutex);
    train->has_crossed = true;
    pthread_cond_signal(&train->cond);                  
    pthread_mutex_unlock(&train->mutex);                
    
    return NULL;
}

/**
 * @brief Joins all train threads that were successfully created.
 *
 * Waits for each threaded train to complete. Logs failures if join fails.
 *
 * @param train_list Pointer to train_list_t containing all trains
 */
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