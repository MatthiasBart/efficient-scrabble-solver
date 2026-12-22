#pragma once

#include "../../model/input.h"
#include "../../model/output.h"

/**
 * Calculates the points of a move from its placements, output->points is ignored.
 * The move has to follow the rules. Without placements the result is 0.
 */
size_t calculate_score(const struct scrabble *input, const struct output *output);
