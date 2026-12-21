#include "board.h"

static const struct direction HORIZONTAL = {1, 0};
static const struct direction VERTICAL = {0, 1};

/* Coordinates left of or above the board wrap around to SIZE_MAX and are therefore rejected too. */
static bool is_on_board(size_t x, size_t y) {
    return x < BOARD_SIZE && y < BOARD_SIZE;
}

bool is_occupied(const struct board_state *board, size_t x, size_t y) {
    return is_on_board(x, y) && board->squares[x][y].solution.character != EMPTY;
}

bool place_tiles(struct board_state *board, const struct output *output) {
    for (size_t i = 0; i < output->placement_count; i++) {
        struct placement placement = output->placements[i];
        if (!is_on_board(placement.x, placement.y) || is_occupied(board, placement.x, placement.y))
            return false;
        board->squares[placement.x][placement.y].solution = placement.tile;
    }
    return true;
}

struct direction main_direction(const struct output *output) {
    bool is_vertical = output->placement_count > 1 && output->placements[0].x == output->placements[1].x;
    return is_vertical ? VERTICAL : HORIZONTAL;
}

static struct direction cross_direction(const struct output *output) {
    return main_direction(output).dx ? VERTICAL : HORIZONTAL;
}

struct run find_run(const struct board_state *board, struct placement placement, struct direction direction) {
    struct run run = {placement.x, placement.y, 0, direction};
    while (is_occupied(board, run.x - direction.dx, run.y - direction.dy)) {
        run.x -= direction.dx;
        run.y -= direction.dy;
    }
    while (is_occupied(board, run.x + run.length * direction.dx, run.y + run.length * direction.dy))
        run.length++;
    return run;
}

size_t find_formed_words(const struct board_state *board, const struct output *output,
                         struct run words[MAX_FORMED_WORDS]) {
    size_t count = 0;
    struct run main_word = find_run(board, output->placements[0], main_direction(output));
    if (main_word.length > 1)
        words[count++] = main_word;

    for (size_t i = 0; i < output->placement_count; i++) {
        struct run cross_word = find_run(board, output->placements[i], cross_direction(output));
        if (cross_word.length > 1)
            words[count++] = cross_word;
    }
    return count;
}
