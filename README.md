# a3 - Train Scheduler
**Assignment Description**: [LINK](https://gitlab.csc.uvic.ca/courses/2025051/CSC360_COSI/course_code/course_notes/-/blob/main/Assignment-Specs/Assignment-3/README.md?ref_type=heads)

## Design Considerations

- **Thread Roles and Locking Responsibilities**:
  - LTS requires a single queue lock (`access_mutex`), the current train’s `mutex` during thread creation and insertion, and `status_mutex` to update `has_trains` and signal STS.
  - STS requires:
    - `access_mutex` to read from both queues
    - Each selected train’s `mutex` to coordinate signaling and completion
    - `status_mutex` to check and wait on `has_trains` via `loaded_cond` when queues are temporarily empty

- **Train Thread Lifecycle and Reaping**:
  - Train threads are created dynamically once their `load_time` is reached.
  - Each train thread immediately blocks on its own `cond` variable until scheduled.
  - Train threads are batch-reaped using `pthread_join()` at the end of the simulation.
    - **Future Extension**: Introduce a reaping thread that joins trains asynchronously once `train->has_crossed == 1`. This requires an additional mutex to isolate `has_crossed` updates from LTS and STS.

- **Condition Variable and Mutex Encapsulation**:
  - Each train owns its own `cond` and `mutex` for reliable, race-free access.
  - Predicate guards are used around all `pthread_cond_wait()` calls to prevent spurious wakeup errors.

- **Priority Queue Synchronization**:
  - Both Eastbound and Westbound queues share a single `access_mutex` to avoid deadlocks from acquiring multiple independent locks.
  - LTS locks only when inserting trains into queues; STS locks when evaluating and popping from both queues.

- **Simulated Clock and Tick Timing**:
  - LTS manages a global simulation clock incremented every 10ms via `nanosleep` wrapper, satisfying the assignment's 0.1s variance accuracy requirement.
  - Train `load_time` and `crossing_time` are interpreted in 10ms simulation ticks.

- **Static Train Selection Strategy**:
  - `get_priority()` uses static variables `last_direction` and `westbound_count` (accessed only by STS) to enforce alternating fairness and prevent Eastbound starvation.

- **Prioritization Policy**:
  Trains are scheduled using the following hierarchy:

    |Order|Description|Handled In|  
    |---|---|---|
    |1st| High-priority before low-priority| get_priority |
    |2nd| Earlier `load_time` before later| heapify_up/down |
    |3rd| Lower `id` (input order) as final tiebreaker | heapify_up/down |

- **Modular Thread Argument Passing**:
  - All threads receive arguments via packed structs (e.g., `queues_t`, `lts_args_t`) rather than relying on global state. This promotes encapsulation and thread safety.

- **Static Memory Model**:
  - All data structures are statically sized (e.g., `train_list`, `heap[MAX_TRAINS]`) with no dynamic allocation.
  - Reduces complexity and ensures bounded memory usage within the MAX_TRAINS limit.
  - **Future Extension**: Dynamic allocation for continiuous scheduling.

## Objects

- **direction_t**:
    - `WEST`: 0
    - `EAST`: 1

- **priority_t**:
    - `LOW`: 0
    - `HIGH`: 1

- **train_t**:
    - `int` `id`: Train ID based on input file order.
    - `direction_t` `heading`: Direction of travel.
    - `priority_t` `priority`: Priority level of train.
    - `int` `load_time`: Number of 10ms ticks to load the train.
    - `int` `crossing_time`: Number of 10ms ticks to cross the track.
    - `pthread_t` `thread`: Thread associated with the train.
    - `pthread_mutex_t` `mutex`: Protects the train’s condition variable and flags.
    - `pthread_cond_t` `cond`: Condition variable signaled by STS when train is scheduled.
    - `bool` `is_scheduled`: Flag set when train is authorized to cross.
    - `bool` `is_threaded`: Flag set when thread has been created and train is in a queue.
    - `bool` `has_crossed`: Flag set when train signals STS that it has crossed

- **train_list_t**:
    - `train_t` `trains[MAX_TRAINS]`: Array of all train structs.
    - `int` `count`: Number of trains currently in the list.

- **priority_queue_t**:
    - `train_t` `*heap[MAX_TRAINS]`: Array of train pointers that define a min heap.
    - `int` `size`: Number of trains in the priority queue.
- **queues_t**:
    - `priority_queue_t` `*wb`: westbound queue
    - `priority_queue_t` `*eb`: eastbound queue
    - `pthread_mutex_t` `access_mutex`: Gives access rights to both queues
    - `pthread_mutex_t` `status_mutex`: allow status to be changed
    - `int` `has_trains`: flag for trains in queue
    - `pthread_cond_t` `loaded_cond`: condition variable for queue loaded status
- **lts_args_t**:
    - `train_list_t` `*train_list`: Array of train structs
    - `queues_t` `*queues`: stuct containing East/Westbound queues
    

## High-level Control Flow

```c
parse_input_file();
initialize_queues();
pthread_create(&LTS_tid, NULL, lts_thread_routine, &lts_args);
pthread_create(&STS_tid, NULL, sts_thread_routine, &queues);
pthread_join(LTS_tid, NULL);
pthread_join(STS_tid, NULL);
join_all_trains();
```

## Thread Logic

### LTS Thread
```c
void *lts_thread_routine(void *arg) {
    lts_args_t *args = (lts_args_t*)arg;
    train_list_t *train_list = args->train_list;
    queues_t *queues = args->queues;

    int train_clock = 0;
    int trains_loaded = 0;

    while (trains_loaded < train_list.count) {
        for (int i = 0; i < train_list.count; i++) {
            train_t *train = &train_list->trains[i];
            // TODO: continue to next iteration if train->is_threaded
            // TODO: lock train mutex
            if (!train->is_threaded && train_clock >= train->load_time) {
                int status = pthread_create(&train->thread, NULL, train_thread_routine, train);
                // TODO: error handle thread creation
                train->is_threaded = true;
                // TODO: lock shared queue mutex
                enqueue(train, &queues)
                // TODO: signal sts that trains available.
                // TODO: unlock shared queue mutex
                // TODO: unlock train mutex
                trains_loaded++;
            }else {
                // TODO: unlock train mutex
            }
        }
        sleep_ms(10);
        train_clock++;
    }
}
```

### STS Thread
```c
void *sts_thread_routine(void *arg) {
    queues_t *queues = (queues_t *)arg;
    int trains_completed = 0;

    while (trains_completed < train_list.count) {
        // TODO: wait until lts signals trains available, validate signal
        // TODO: lock shared queue mutex;
        train_t *train = get_priority(&queues);
        // TODO: unlock shared queue mutex;
        if (train != NULL) {
            // TODO: lock train mutex
            train->is_scheduled = 1;
            pthread_cond_signal(&train->cond);
            // TODO: wait until train signals completion, validate signal
            // TODO: unlock train mutex
            
            trains_completed++;
        }else {
            sleep_ms(1);
        }
        
    }
}
```

```c
void *train_thread_routine(void *arg) {
    train_t train = (train_t*) arg;
    // TODO: lock train mutex
    while(!train->is_scheduled) {
        // TODO: cond_wait: OS blocks thread, waits for cond
    // TODO: unlock train mutex
    // TODO: else: simulate crossing, sleep for crossing_time
    // TODO: signal train completed
    return
    }
}
```

```c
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
```

## Function Responsibilities
Main:
- `parse_input_file()`: Parses input and initializes train structs.
- `initialize_queues()`: Sets up both direction queues and their mutexes.
- `lts_thread_routine()`: Simulates clock and inserts ready trains into queues.
- `sts_thread_routine()`: Schedules trains fairly and signals them.
- `train_thread_routine()`: Waits for signal, simulates crossing, and notifies STS.
- `join_all_trains()`: Joins any train threads started during simulation.

Priority Queue:
- `heapify_up(queue)`: Bubble up newly added leaf
- `heapify_down(queue)`: Bubble down recently swapped leaf to root
- `swap(queue, i, j)`: Swap two values at indexes
- `enqueue(queue)`: Add a new element to the queue
- `dequeue(queue)`: Remove first element from the queue 
- `peek(queue)`: Look at first element 

    **Prioritize by**: load_time -> train ID

Utilities:
- `sleep_ms()`: nanosleep wrapper for ms

