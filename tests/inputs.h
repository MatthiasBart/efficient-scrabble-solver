#pragma once

#include "../model/input.h"

struct word_list {
    struct word *words;
    size_t count;
};

struct test_input {
    const char *name;
    struct scrabble scrabble;
};

/** Inputs loaded from a binary inputs file, the tiles and words point into the mapped file. */
struct test_inputs {
    struct test_input *items;
    size_t count;
    struct word_list *word_lists;
    size_t word_list_count;
    void *file;
    size_t file_size;
};

/** Loads all inputs of a file written by convert. Exits the program with a message if that fails. */
struct test_inputs load_inputs(const char *path);

/** Releases all memory of the inputs. */
void free_inputs(struct test_inputs *inputs);
