#pragma once

#include "shared.h"

struct scrabble { 
    struct tile *tiles;
    size_t tiles_length;

    struct word *words; 
    size_t words_count;
    
    struct board_state state;
};
