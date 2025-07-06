# Train Scheduler – CSC360 Assignment 3

A multithreaded railway simulation that schedules trains using POSIX threads, mutexes, condition variables, and statically allocated binary heap priority queues.. Each train is dispatched according to load time, priority level, and fairness rules to avoid starvation.

## Features

- Clock-driven simulation in 10ms ticks
- Dynamic train threading with mutex/condition encapsulation
- Short-term and long-term scheduling (STS / LTS threads)
- Directional priority queues using min-heap logic
- Full Doxygen documentation for all modules

## Input Format

Each line of the input file describes one train:
```
<Direction> <load_time> <cross_time>
```
- Direction: `W` or `E` = High priority; `w` or `e` = Low priority  
- All time values are in 10ms ticks

### Example
```
W 50 15
e 75 20
E 80 10
```

## Build Instructions

### Requirements
- GCC or Clang
- POSIX thread support
- `make` utility

### Build
```bash
make
```

### Run
```bash
./mts <input.txt>
```

### Clean
```bash
make clean
```

## Thread Architecture

- `Clock`: Advances global time every 10ms
- `LTS`: Launches train threads once `load_time` is reached
- `STS`: Schedules trains from queues to track
- `Train`: Waits on condition, simulates crossing, signals STS

## Scheduling Strategy

1. Only one train may be on the main track at a time.
2. Only trains that have finished loading (i.e., reached `load_time`) are eligible to cross.
3. Among loaded trains:
    - The train with **high priority** is chosen first.
4. If multiple loaded trains have the same priority:
    - If traveling in the same direction:
        - The train with the **earlier `load_time`** is chosen.
        - If `load_time` is equal, the train with the **lower input ID** (i.e., earlier in the input file) is chosen.
    - If traveling in opposite directions:
        - The train heading in the **opposite direction of the last train to cross** is chosen.
        - If no train has crossed yet, favor the **Westbound** train.
5. **Fairness Rule**:
    - After **two consecutive trains** cross in the same direction, a train waiting in the **opposite direction** must be scheduled next if available.

## Documentation

To generate docs:
```bash
doxygen Doxyfile
```

Output lives in:  
`docs/html/index.html`

## Future Extensions

- Train reaping via monitor thread
- Dynamic train list allocation beyond MAX_TRAINS

---
> _Documentation supported in part by Microsoft Copilot._  
> _Citation: Microsoft Copilot. (2025). Train Scheduler Documentation Support. Retrieved from https://copilot.microsoft.com_