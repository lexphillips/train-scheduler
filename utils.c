#include <stdio.h>
#include "utils.h"

void print_train_list(train_list_t *train_list) {
    if (!train_list) {
        printf("List is NULL\n");
        return;
    }

    printf("Total trains: %d\n", train_list->count);
    for (int i = 0; i < train_list->count; i++) {
        train_t *train = &train_list->trains[i];
        printf("Train %d:\n"
               "\theading: %s\n"
               "\tpriority: %s\n"
               "\tload time: %d\n"
               "\tcross time: %d\n",
               train->id,
               train->heading == WEST ? "WEST" : "EAST",
               train->priority == LOW ? "LOW" : "HIGH",
               train->load_time,
               train->crossing_time);
    }
}