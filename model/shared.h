#pragma once

#include <stddef.h>

#define EMPTY '\0'
#define JOKER '?'

struct word {
    char *characters;
    size_t length;
};

struct tile {
    char character;
    size_t weight;
};

struct square {
    struct tile solution; //empty when tile.character is EMPTY
    int letter_multiplier; //fixed
    int word_multiplier; //fixed
};

struct board_state {
    struct square squares[15][15];
};