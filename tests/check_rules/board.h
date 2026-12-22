#pragma once

#include <stdbool.h>

#include "../../model/output.h"

#define BOARD_SIZE 15
#define MAX_PLACEMENTS 7
#define MAX_FORMED_WORDS (MAX_PLACEMENTS + 1)

/** The step from one square to the next, either to the right or down. */
struct direction {
    size_t dx, dy;
};

/** A sequence of occupied squares that is enclosed by empty squares or the border. */
struct run {
    size_t x, y;
    size_t length;
    struct direction direction;
};

/** Returns whether the square contains a tile. Squares outside of the board do not. */
bool is_occupied(const struct board_state *board, size_t x, size_t y);

/** Puts all placements on the board. Returns false if a square is occupied or outside of the board. */
bool place_tiles(struct board_state *board, const struct output *output);

/** Returns the direction in which the tiles are placed, a single tile counts as horizontal. */
struct direction main_direction(const struct output *output);

/** Finds the run in the given direction that contains the placement. */
struct run find_run(const struct board_state *board, struct placement placement, struct direction direction);

/**
 * Collects the main word and all cross words of a move whose tiles are already on the board.
 * A single letter is not a word. Returns the number of words.
 */
size_t find_formed_words(const struct board_state *board, const struct output *output,
                         struct run words[MAX_FORMED_WORDS]);
