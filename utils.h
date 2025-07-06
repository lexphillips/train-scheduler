/**
 * @file utils.h
 * @brief Utility functions for formatted output, timing, and simulation support.
 *
 * Provides helper routines for thread-safe logging, train list inspection,
 * time formatting, and clock setup for a multithreaded railway simulation.
 */

#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <pthread.h>
#include "train.h"

/**
 * @brief Thread-safe formatted output.
 *
 * Wraps fprintf with mutex locking to prevent concurrent stream access.
 *
 * @param stream The file stream to write to (e.g., stdout, stderr)
 * @param format The format string
 * @param ... Additional arguments to format
 * @return Number of characters printed, or a negative value on error
 */
int safe_fprintf(FILE *stream, const char *format, ...);

/**
 * @brief Displays all train details from the list.
 *
 * Shows train ID, heading, priority, load and cross times.
 *
 * @param train_list Pointer to train list structure
 */
void print_train_list(train_list_t *train_list);

/**
 * @brief Sleeps the current thread for a specified duration.
 *
 * Uses nanosleep with interruption handling.
 *
 * @param milliseconds Duration in milliseconds
 */
void sleep_ms(long milliseconds);

/**
 * @brief Formats simulation ticks into HH:MM:SS.T string.
 *
 * Converts internal clock ticks to human-readable timestamp.
 *
 * @param buffer Destination buffer
 * @param size Buffer size in bytes
 * @param ms Simulation time (in 10ms ticks)
 */
void format_time(char *buffer, size_t size, long ms);

/**
 * @brief Initializes the shared simulation clock structure.
 *
 * Sets time to 0 and prepares mutex for synchronization.
 *
 * @param clock Pointer to train_clock_t instance
 */
void initialize_clock(train_clock_t *clock);

/**
 * @brief Signals the simulation clock thread to stop.
 *
 * Updates the control flag in the clock structure to gracefully terminate
 * the clock thread loop.
 *
 * @param clock Pointer to a train_clock_t instance whose thread should be stopped.
 */
void clock_stop(train_clock_t *clock); 

#endif // UTILS_H
