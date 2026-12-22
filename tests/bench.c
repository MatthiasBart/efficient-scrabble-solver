#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../model/solver.h"
#include "inputs.h"

static size_t solve_all(const struct test_inputs *inputs) {
    size_t points = 0;
    for (size_t i = 0; i < inputs->count; i++)
        points += solve(&inputs->items[i].scrabble).points;
    return points;
}

/**
 * Loads all inputs of a binary inputs file and solves each of them once.
 * The mode "load" only loads, so that the costs of loading can be measured separately.
 * Usage: bench solve|load <inputs file>
 */
int main(int argc, char *argv[]) {
    if (argc != 3 || (strcmp(argv[1], "solve") != 0 && strcmp(argv[1], "load") != 0)) {
        fprintf(stderr, "Usage: %s solve|load <inputs file>\n", argv[0]);
        return EXIT_FAILURE;
    }

    struct test_inputs inputs = load_inputs(argv[2]);
    if (strcmp(argv[1], "solve") == 0)
        printf("%zu points\n", solve_all(&inputs));
    free_inputs(&inputs);
    return EXIT_SUCCESS;
}
