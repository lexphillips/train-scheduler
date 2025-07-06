# Design Overview – Train Scheduler

## Thread Roles and Locking Responsibilities

### Clock
- Advances simulation time by 10ms per tick via a dedicated thread
- Signals tick boundary using `tick_cond` immediately after updating `clock->time`
- Uses `clock->mutex` to guard time access
- Uses `clock_stop()` to terminate safely before thread join

### LTS (Long-Term Scheduler)
- Continuously checks `clock->time` to thread trains when `load_time` is reached
- Locks each train’s `mutex` during thread creation
- Uses `access_mutex` to insert trains into the appropriate priority queue
- Updates `has_trains` using `status_mutex` and signals STS via `loaded_cond`
- Does **not** directly interact with `tick_cond` or `complete_tick`

### STS (Short-Term Scheduler)
- Waits on `loaded_cond` via `status_mutex` to detect new train arrivals
- Waits on `tick_cond` via `tick_mutex` to ensure LTS has finished processing for the current tick
- Uses `access_mutex` to dequeue the next eligible train
- Locks the target train's `mutex` to signal its crossing and wait for completion

## Train Thread Lifecycle

- Spawned by LTS when `clock->time ≥ load_time`
- Immediately blocks on its own `cond` until STS signals it
- Simulates crossing using `sleep_ms(crossing_time * 10)`
- Waits until `clock->time ≥ load_time + crossing_time`
- Sets `has_crossed = true` and signals STS before exiting

## Condition Variable Strategy

- Each train owns its own `mutex` and `cond` for lifecycle control
- STS waits on `loaded_cond` for train availability
- STS also waits on `tick_cond` to synchronize with clock ticks
- All `cond_wait` calls use guarded predicates to avoid spurious wakeups

## Scheduling Fairness

`get_priority()` ensures directional balance:
- Uses `last_direction` and `westbound_count` to track scheduling history
- Favors Eastbound after two consecutive Westbound dispatches
- If no train has crossed yet, favors Westbound

## Priority Order

| Rank | Rule                          | Enforced In            |
|------|-------------------------------|------------------------|
| 1st  | High-priority before low      | `get_priority()`       |
| 2nd  | Earlier `load_time` wins      | `heapify_up/down()`    |
| 3rd  | Lower train ID breaks ties    | `heapify_up/down()`    |

## Core Structures

### `train_t`
- Contains `heading`, `priority`, `load_time`, `crossing_time`, and threading flags
- Owns a dedicated `mutex` and `cond` for internal synchronization
- Tracks whether it has been threaded and whether it has crossed

### `train_list_t`
- Fixed-size array of `train_t`
- Number of active trains stored in `train_list.count`

### `priority_queue_t`
- Min-heap of train pointers ordered according to priority rules
- Separate queues for Eastbound and Westbound trains

### `queues_t`
- Contains both `eastbound` and `westbound` priority queues
- Synchronizes queue access with `access_mutex`
- Signals availability via `status_mutex` and `loaded_cond`

### `train_clock_t`
- Global simulation clock incremented in 10ms ticks
- Protects time reads/writes with `mutex`
- Coordinates STS timing via `tick_cond` and `complete_tick`
- Terminated safely using `clock_stop()`

### `scheduler_thread_args_t`
- Structure bundling `train_list`, `queues`, and `clock`
- Passed into LTS and STS threads at initialization

## Function Overview

### Core
- `parse_input_file()` — Reads and validates train input from file
- `initialize_queues()` — Initializes queue structures and sync primitives
- `initialize_clock()` — Initializes clock structure.
- `join_all_trains()` — Waits for each train thread to complete
- `clock_stop()` — Signals the clock thread to exit its loop

### Queue Ops
- `enqueue()`, `dequeue()`, `peek()` — Priority queue interface
- `heapify_up()` / `heapify_down()` — Maintains proper ordering
- `is_higher_priority()` — Applies rules for load time and train ID

### Utility
- `safe_fprintf()` — Thread-safe output with mutex-protected streams
- `sleep_ms()` — Portable nanosleep wrapper for millisecond delays
- `format_time()` — Converts tick count to HH:MM:SS string

## Future Extensions
- Reaping thread for asynchronous train cleanup
- Dynamic train allocation using linked list or vector

---
> _Documentation supported in part by Microsoft Copilot._  
> _Citation: Microsoft Copilot. (2025). Train Scheduler Documentation Support. Retrieved from https://copilot.microsoft.com_
