#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ctype.h>
#include "train.h"
#include "utils.h"
#include "queue.h"
#include "thread_routines.h"



train_list_t *parse_input_file(FILE *file, train_list_t *train_list) {
    char line[100], priority_heading;
    int load_time, crossing_time;
    int i = 0;
    train_list->count = 0;

    if (!file || !train_list) {
        fprintf(stderr, "File or train list is null.\n");
        return NULL;
    }

    while (fgets(line, sizeof(line), file)) {
        if (sscanf(line, "%c %d %d", &priority_heading, &load_time, &crossing_time) == 3) {
            if (i >= MAX_TRAINS) {
                fprintf(stderr, "Exceeded MAX_TRAINS limit (%d).\n", MAX_TRAINS);
                return NULL;
            }

            if (load_time < 0 || crossing_time < 0) {
                fprintf(stderr, "Negative time values not allowed: load=%d, cross=%d\n", load_time, crossing_time);
                return NULL;
            }

            train_t train;

            // Priority and heading parsing
            if (tolower(priority_heading) == 'w') {
                train.heading = WEST;
                train.priority = islower(priority_heading) ? LOW : HIGH;
            } else if (tolower(priority_heading) == 'e') {
                train.heading = EAST;
                train.priority = islower(priority_heading) ? LOW : HIGH;
            } else {
                fprintf(stderr, "Invalid direction: %c\n", priority_heading);
                return NULL;
            }

            train.id = i;
            train.load_time = load_time;
            train.crossing_time = crossing_time;
            train.is_scheduled = false;
            train.is_threaded = false;
            train.has_crossed = false;

            if (pthread_mutex_init(&train.mutex, NULL) != 0 ||
                pthread_cond_init(&train.cond, NULL) != 0) {
                fprintf(stderr, "Failed to initialize mutex or cond var for train %d\n", i);
                return NULL;
            }

            train_list->trains[i++] = train;
            train_list->count++;
        } else {
            fprintf(stderr, "Invalid line format: expected <w|W|e|E> <int> <int>, got: %s\n", line);
            return NULL;
        }
    }
    return train_list;
}



int main(int argc, char *argv[]) {
    if(argc < 2) {
        fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
        return EXIT_FAILURE;
    }

    FILE *file = fopen(argv[1], "r");
    if(file == NULL) {
        perror("Failed to open file.");
        return EXIT_FAILURE;
    }

    train_list_t train_list;
    bool valid_parse = parse_input_file(file, &train_list);
    if(valid_parse) {
        queues_t queues;
        initialize_queues(&queues);

        train_clock_t clock;
        initialize_clock(&clock);

        routine_args_t routine_args = {
            .train_list = &train_list,
            .queues = &queues,
            .clock = &clock
        };

        pthread_t clock_tid;
        pthread_create(&clock_tid, NULL, clock_thread_routine, &clock);

        pthread_t LTS_tid; 
        pthread_create(&LTS_tid, NULL, lts_thread_routine, &routine_args);

        pthread_t STS_tid;
        pthread_create(&STS_tid, NULL, sts_thread_routine, &routine_args);

        pthread_join(LTS_tid, NULL);
        pthread_join(STS_tid, NULL);

        join_all_trains(&train_list);

    }else {
        fprintf(stderr, "Failed to parse file\n");
        fclose(file);
        return EXIT_FAILURE;
    }
    fclose(file);

    return EXIT_SUCCESS;
}