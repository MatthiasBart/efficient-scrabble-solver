#pragma once

#include "../../model/input.h"
#include "../../model/output.h"

/**
 * Checks the placements of a move against the rules of Scrabble, output->points is ignored.
 * Returns a description of the first violated rule, or NULL if the move is valid.
 * An output without placements is always valid.
 */
const char *find_rule_violation(const struct scrabble *input, const struct output *output);
