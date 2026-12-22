#include "../model/solver.h"
#include "check_rules/rules.h"
#include "check_rules/score.h"
#include "inputs.h"

#include <stdio.h>
#include <stdlib.h>

static int failure_count = 0;

static void expect_valid_move(const char *test_name, const struct scrabble *input) {
    struct output output = solve(input);
    const char *violation = find_rule_violation(input, &output);
    if (violation) {
        printf("FAIL %s: %s\n", test_name, violation);
        failure_count++;
        return;
    }

    size_t expected_points = calculate_score(input, &output);
    if (output.points != expected_points) {
        printf("FAIL %s: expected %zu points, got %zu\n", test_name, expected_points, output.points);
        failure_count++;
        return;
    }
    printf("PASS %s\n", test_name);
}

/**
 * Solves every input of a binary inputs file and checks the move against the rules and its points.
 * Usage: test <inputs file>
 */
int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <inputs file>\n", argv[0]);
        return EXIT_FAILURE;
    }

    struct test_inputs inputs = load_inputs(argv[1]);
    for (size_t i = 0; i < inputs.count; i++)
        expect_valid_move(inputs.items[i].name, &inputs.items[i].scrabble);
    free_inputs(&inputs);

    printf("%d failed\n", failure_count);
    return failure_count == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
