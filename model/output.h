#pragma once

#include <stddef.h>
#include "shared.h"

struct placement {
    size_t x, y;
    struct tile tile; // here joker, would have a valid character but weight 0
};

struct output {
    size_t points; //points of my round
    struct placement placements[7]; //placements i made
    size_t placement_count;
};
