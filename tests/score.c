#include "score.h"

#include "board.h"

#define ALL_TILES_BONUS 50

static size_t score_word(const struct board_state *before, const struct board_state *after, struct run run) {
    size_t sum = 0, word_multiplier = 1;
    for (size_t i = 0; i < run.length; i++) {
        size_t x = run.x + i * run.direction.dx, y = run.y + i * run.direction.dy;
        struct square square = after->squares[x][y];
        bool is_new = !is_occupied(before, x, y);
        sum += square.solution.weight * (is_new ? square.letter_multiplier : 1);
        word_multiplier *= is_new ? square.word_multiplier : 1;
    }
    return sum * word_multiplier;
}

size_t calculate_score(const struct scrabble *input, const struct output *output) {
    if (output->placement_count == 0)
        return 0;

    struct board_state after = input->state;
    place_tiles(&after, output);

    struct run words[MAX_FORMED_WORDS];
    size_t word_count = find_formed_words(&after, output, words);
    size_t points = output->placement_count == MAX_PLACEMENTS ? ALL_TILES_BONUS : 0;
    for (size_t i = 0; i < word_count; i++)
        points += score_word(&input->state, &after, words[i]);
    return points;
}
