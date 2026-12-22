/* open, fstat and mmap are part of POSIX, not of C11. */
#define _POSIX_C_SOURCE 200809L

#include "inputs.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "gen_input/inputs_format.h"

static void fail(const char *message) {
    fprintf(stderr, "%s\n", message);
    exit(EXIT_FAILURE);
}

static void fail_with_errno(const char *path) {
    perror(path);
    exit(EXIT_FAILURE);
}

static void *allocate_array(size_t count, size_t element_size) {
    void *array = calloc(count > 0 ? count : 1, element_size);
    if (!array)
        fail("out of memory");
    return array;
}

/* The mapping is writable and private, because the model uses non-const pointers:
 * a solver that writes through them changes only its own copy, never the file. */
static void *map_file(const char *path, size_t *size) {
    int descriptor = open(path, O_RDONLY);
    if (descriptor == -1)
        fail_with_errno(path);

    struct stat stats;
    if (fstat(descriptor, &stats) == -1)
        fail_with_errno(path);

    void *file = mmap(NULL, stats.st_size, PROT_READ | PROT_WRITE, MAP_PRIVATE, descriptor, 0);
    if (file == MAP_FAILED)
        fail_with_errno(path);

    close(descriptor);
    *size = stats.st_size;
    return file;
}

static void *find_array(const struct test_inputs *inputs, uint64_t offset, uint64_t count, size_t element_size) {
    if (offset > inputs->file_size || count > (inputs->file_size - offset) / element_size)
        fail("inputs file is corrupt");
    return (char *)inputs->file + offset;
}

static struct word_list load_word_list(const struct test_inputs *inputs, const struct stored_word_list *stored) {
    const struct stored_word *stored_words =
        find_array(inputs, stored->words_offset, stored->word_count, sizeof *stored_words);

    struct word_list list = {allocate_array(stored->word_count, sizeof *list.words), stored->word_count};
    for (size_t i = 0; i < list.count; i++) {
        list.words[i].characters = find_array(inputs, stored_words[i].characters_offset, stored_words[i].length, 1);
        list.words[i].length = stored_words[i].length;
    }
    return list;
}

static void load_word_lists(struct test_inputs *inputs, const struct stored_header *header) {
    const struct stored_word_list *stored_lists =
        find_array(inputs, header->word_lists_offset, header->word_list_count, sizeof *stored_lists);

    inputs->word_list_count = header->word_list_count;
    inputs->word_lists = allocate_array(inputs->word_list_count, sizeof *inputs->word_lists);
    for (size_t i = 0; i < inputs->word_list_count; i++)
        inputs->word_lists[i] = load_word_list(inputs, &stored_lists[i]);
}

static struct test_input load_item(const struct test_inputs *inputs, struct stored_input *stored) {
    if (stored->word_list_index >= inputs->word_list_count || stored->tiles_length > MAX_TILES ||
        stored->name[INPUT_NAME_SIZE - 1] != '\0')
        fail("inputs file is corrupt");

    struct word_list list = inputs->word_lists[stored->word_list_index];
    struct test_input item = {stored->name, {stored->tiles, stored->tiles_length, list.words, list.count, stored->state}};
    return item;
}

static void load_items(struct test_inputs *inputs, const struct stored_header *header) {
    struct stored_input *stored_inputs = find_array(inputs, header->inputs_offset, header->input_count, sizeof *stored_inputs);

    inputs->count = header->input_count;
    inputs->items = allocate_array(inputs->count, sizeof *inputs->items);
    for (size_t i = 0; i < inputs->count; i++)
        inputs->items[i] = load_item(inputs, &stored_inputs[i]);
}

struct test_inputs load_inputs(const char *path) {
    struct test_inputs inputs = {0};
    inputs.file = map_file(path, &inputs.file_size);

    const struct stored_header *header = find_array(&inputs, 0, 1, sizeof *header);
    load_word_lists(&inputs, header);
    load_items(&inputs, header);
    return inputs;
}

void free_inputs(struct test_inputs *inputs) {
    for (size_t i = 0; i < inputs->word_list_count; i++)
        free(inputs->word_lists[i].words);
    free(inputs->word_lists);
    free(inputs->items);
    munmap(inputs->file, inputs->file_size);
    *inputs = (struct test_inputs){0};
}
