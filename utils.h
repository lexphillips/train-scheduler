#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <pthread.h>
#include "train.h"

int safe_fprintf(FILE *stream, const char *format, ...);
void print_train_list(train_list_t *train_list);
void sleep_ms(long milliseconds);
void format_time(char *buffer, size_t size, long ms);
void initialize_clock(train_clock_t *clock);

#endif // UTILS_H