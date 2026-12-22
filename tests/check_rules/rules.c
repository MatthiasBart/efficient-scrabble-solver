#include "rules.h"

#include <string.h>

#include "board.h"

#define CENTER 7

//
// HELPERS
// 

static bool is_board_empty(const struct board_state *board) {
    for (size_t x = 0; x < BOARD_SIZE; x++)
        for (size_t y = 0; y < BOARD_SIZE; y++)
            if (is_occupied(board, x, y))
                return false;
    return true;
}

static bool take_tile(const struct scrabble *input, bool *used, struct tile wanted) {
    for (size_t i = 0; i < input->tiles_length; i++) {
        struct tile tile = input->tiles[i];
        if (!used[i] && tile.character == wanted.character && tile.weight == wanted.weight)
            return used[i] = true;
    }
    return false;
}

static bool uses_only_available_tiles(const struct scrabble *input, const struct output *output) {
    const struct tile joker = {JOKER, 0};
    bool used[MAX_PLACEMENTS] = {false};

    for (size_t i = 0; i < output->placement_count; i++) {
        struct tile tile = output->placements[i].tile;
        if (tile.character == JOKER || tile.character == EMPTY)
            return false;
        if (take_tile(input, used, tile))
            continue;
        if (tile.weight != 0 || !take_tile(input, used, joker))
            return false;
    }
    return true;
}

static bool is_in_one_line(const struct output *output) {
    bool same_x = true, same_y = true;
    for (size_t i = 1; i < output->placement_count; i++) {
        same_x &= output->placements[i].x == output->placements[0].x;
        same_y &= output->placements[i].y == output->placements[0].y;
    }
    return same_x || same_y;
}

static bool has_no_gaps(const struct board_state *board, const struct output *output) {
    struct run run = find_run(board, output->placements[0], main_direction(output));
    for (size_t i = 0; i < output->placement_count; i++) {
        /* All placements share one line, so one of the two differences is always 0. */
        size_t offset = (output->placements[i].x - run.x) + (output->placements[i].y - run.y);
        if (offset >= run.length)
            return false;
    }
    return true;
}

static bool covers_center(const struct output *output) {
    for (size_t i = 0; i < output->placement_count; i++)
        if (output->placements[i].x == CENTER && output->placements[i].y == CENTER)
            return true;
    return false;
}

static bool touches_existing_tile(const struct board_state *board, const struct output *output) {
    for (size_t i = 0; i < output->placement_count; i++) {
        size_t x = output->placements[i].x, y = output->placements[i].y;
        if (is_occupied(board, x - 1, y) || is_occupied(board, x + 1, y) ||
            is_occupied(board, x, y - 1) || is_occupied(board, x, y + 1))
            return true;
    }
    return false;
}

static bool is_in_word_list(const struct scrabble *input, const struct board_state *board, struct run run) {
    char characters[BOARD_SIZE];
    for (size_t i = 0; i < run.length; i++)
        characters[i] = board->squares[run.x + i * run.direction.dx][run.y + i * run.direction.dy].solution.character;

    for (size_t i = 0; i < input->words_count; i++)
        if (input->words[i].length == run.length && memcmp(input->words[i].characters, characters, run.length) == 0)
            return true;
    return false;
}

//
// CHECKS
// 

static const char *find_placement_violation(const struct scrabble *input, const struct output *output,
                                            const struct board_state *after) {
    if (!is_in_one_line(output))
        return "tiles are not in one row or column";
    if (!has_no_gaps(after, output))
        return "tiles do not form one contiguous word";
    if (!is_board_empty(&input->state))
        return touches_existing_tile(&input->state, output) ? NULL : "move does not touch an existing tile";
    if (output->placement_count < 2)
        return "first move has fewer than two tiles";
    if (!covers_center(output))
        return "first move does not cover the center";
    return NULL;
}

static const char *find_word_violation(const struct scrabble *input, const struct output *output,
                                       const struct board_state *after) {
    struct run words[MAX_FORMED_WORDS];
    size_t word_count = find_formed_words(after, output, words);

    for (size_t i = 0; i < word_count; i++)
        if (!is_in_word_list(input, after, words[i]))
            return "formed word is not in the word list";
    return NULL;
}

const char *find_rule_violation(const struct scrabble *input, const struct output *output) {
    if (output->placement_count > MAX_PLACEMENTS)
        return "more than 7 tiles are placed";
    if (output->placement_count == 0)
        return NULL;
    if (!uses_only_available_tiles(input, output))
        return "placed tile is not available";

    struct board_state after = input->state;
    if (!place_tiles(&after, output))
        return "tile is outside of the board or on an occupied square";

    const char *violation = find_placement_violation(input, output, &after);
    return violation ? violation : find_word_violation(input, output, &after);
}
