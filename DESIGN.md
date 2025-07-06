# Design Overview – Train Scheduler

## Thread Roles and Locking Responsibilities

### LTS
- Uses `access_mutex` to insert trains into queues
- Locks each train’s `mutex` during thread creation
- Updates `has_trains` using `status_mutex` and signals STS via `loaded_cond`

### STS
- Waits on `loaded_cond` via `status_mutex`
- Locks `access_mutex` to dequeue priority train
- Locks train `mutex` to schedule and wait for crossing completion

## Train Thread Lifecycle

- Thread is launched by LTS when `load_time` is met
- Immediately blocks on its own `cond` until STS schedules it
- Simulates crossing using `sleep_ms(crossing_time * 10)`
- Signals STS when `has_crossed = true`

## Condition Variable Strategy

- Each train owns its own `mutex` and `cond`
- All `cond_wait` calls use predicate guards to avoid spurious wakeups
- Queue-level signaling uses `loaded_cond` for STS coordination

## Scheduling Fairness

`get_priority()` ensures directional balance:
- Static `last_direction` and `westbound_count` guide selection
- After 2 consecutive westbound picks, Eastbound is favored

## Priority Order

| Rank | Rule                          | Enforced In            |
|------|-------------------------------|------------------------|
| 1st  | High-priority before low      | `get_priority()`       |
| 2nd  | Earlier `load_time` wins      | `heapify_up/down()`    |
| 3rd  | Lower train ID breaks ties    | `heapify_up/down()`    |

## Core Structures

### `train_t`
- `heading`, `priority`, `load_time`, `crossing_time`, threading flags
- Owns `mutex` and `cond` for internal control

### `train_list_t`
- Fixed-size array of `train_t`
- Count tracked with `train_list.count`

### `priority_queue_t`
- Min-heap of train pointers based on scheduling priority

### `queues_t`
- Contains east/west queues and shared mutexes for access and status

### `scheduler_thread_args_t`
- Packs `train_list`, `queues`, and `clock` for thread routines

## Function Overview

### Core
- `parse_input_file()` — Reads and validates train input
- `initialize_queues()` — Sets up queues and sync primitives
- `join_all_trains()` — Waits for each threaded train to finish

### Queue Ops
- `enqueue()`, `dequeue()`, `peek()` — Min-heap interface
- `heapify_up()` / `heapify_down()` — Maintains priority structure
- `is_higher_priority()` — Implements load-time and ID tiebreaker

### Utility
- `safe_fprintf()` — Mutex-protected logging
- `sleep_ms()` — Interrupt-safe nanosleep wrapper
- `format_time()` — Formats ticks to readable clock string

## Future Extensions

- Reaping thread for asynchronous train cleanup
- Dynamic train allocation using linked list or vector


---
> _Documentation supported in part by Microsoft Copilot._  
> _Citation: Microsoft Copilot. (2025). Train Scheduler Documentation Support. Retrieved from https://copilot.microsoft.com_
