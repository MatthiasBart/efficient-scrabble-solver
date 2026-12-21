#include "../model/solver.h"
#include "rules.h"
#include "score.h"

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

int main(void) {
    printf("%d failed\n", failure_count);
    return failure_count == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
