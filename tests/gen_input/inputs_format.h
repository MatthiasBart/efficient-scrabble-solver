#pragma once

#include <stdint.h>

#include "../../model/shared.h"

#define MAX_TILES 7
#define INPUT_NAME_SIZE 64

/**
 * Layout of the binary inputs file, all offsets count bytes from the start of the file.
 * The file stores structs of the model directly and is therefore only valid on the platform that wrote it.
 * Order in the file: header, inputs, word lists, words of each list, characters of all words.
 */
struct stored_header {
    uint64_t input_count;
    uint64_t inputs_offset;
    uint64_t word_list_count;
    uint64_t word_lists_offset;
};

struct stored_input {
    char name[INPUT_NAME_SIZE];
    uint64_t word_list_index;
    uint64_t tiles_length;
    struct tile tiles[MAX_TILES];
    struct board_state state;
};

struct stored_word_list {
    uint64_t word_count;
    uint64_t words_offset;
};

struct stored_word {
    uint64_t length;
    uint64_t characters_offset;
};
