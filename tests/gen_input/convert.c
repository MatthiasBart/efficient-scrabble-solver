/* getline is part of POSIX, not of C11. */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../check_rules/board.h"
#include "inputs_format.h"

#define MAX_WORD_LISTS 16
#define WORD_LIST_NAME_SIZE 64
#define PATH_SIZE 512

/* The words are not copied, their offsets point into the characters of the file. */
struct word_list_file {
    char name[WORD_LIST_NAME_SIZE];
    char *characters;
    size_t size;
    struct stored_word *words;
    size_t word_count;
};

struct conversion {
    const char *words_directory;
    struct stored_input *inputs;
    size_t input_count;
    struct word_list_file word_lists[MAX_WORD_LISTS];
    size_t word_list_count;
};

struct line_reader {
    FILE *file;
    const char *path;
    size_t line_number;
    char *line;
    size_t capacity;
};

/* Standard English board: T triple word, D double word, t triple letter, d double letter. */
static const char *const MULTIPLIER_LAYOUT[BOARD_SIZE] = {
    "T..d...T...d..T",
    ".D...t...t...D.",
    "..D...d.d...D..",
    "d..D...d...D..d",
    "....D.....D....",
    ".t...t...t...t.",
    "..d...d.d...d..",
    "T..d...D...d..T",
    "..d...d.d...d..",
    ".t...t...t...t.",
    "....D.....D....",
    "d..D...d...D..d",
    "..D...d.d...D..",
    ".D...t...t...D.",
    "T..d...T...d..T",
};

//
// HELPERS
//

static void fail(const char *path, const char *message) {
    fprintf(stderr, "%s: %s\n", path, message);
    exit(EXIT_FAILURE);
}

static void fail_at(const struct line_reader *reader, const char *message) {
    fprintf(stderr, "%s:%zu: %s\n", reader->path, reader->line_number, message);
    exit(EXIT_FAILURE);
}

static void *allocate_array(size_t count, size_t element_size) {
    void *array = calloc(count > 0 ? count : 1, element_size);
    if (!array)
        fail("convert", "out of memory");
    return array;
}

static FILE *open_file(const char *path, const char *mode) {
    FILE *file = fopen(path, mode);
    if (!file) {
        perror(path);
        exit(EXIT_FAILURE);
    }
    return file;
}

static int is_upper_letter(char character) {
    return character >= 'A' && character <= 'Z';
}

static int is_lower_letter(char character) {
    return character >= 'a' && character <= 'z';
}

static size_t weight_of(char letter) {
    /* Weights of the English edition from A to Z. */
    static const size_t weights[] = {1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3,
                                     1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10};
    return weights[letter - 'A'];
}

//
// INPUTS
//

/* Skips comment lines starting with '#' and removes the line ending. */
static char *read_line(struct line_reader *reader) {
    do {
        if (getline(&reader->line, &reader->capacity, reader->file) == -1)
            fail_at(reader, "unexpected end of file");
        reader->line_number++;
    } while (reader->line[0] == '#');

    reader->line[strcspn(reader->line, "\r\n")] = '\0';
    return reader->line;
}

static const char *read_field(struct line_reader *reader, const char *key) {
    const char *line = read_line(reader);
    size_t key_length = strlen(key);
    if (strncmp(line, key, key_length) != 0)
        fail_at(reader, "unexpected key, expected are 'words:', 'tiles:' and 'board:' in this order");

    const char *value = line + key_length;
    while (*value == ' ')
        value++;
    return value;
}

static void copy_input_name(const char *path, char name[INPUT_NAME_SIZE]) {
    const char *file_name = strrchr(path, '/') ? strrchr(path, '/') + 1 : path;
    size_t length = strcspn(file_name, ".");
    if (length >= INPUT_NAME_SIZE)
        fail(path, "file name is too long");
    memcpy(name, file_name, length);
}

static void parse_tiles(const struct line_reader *reader, const char *text, struct stored_input *input) {
    input->tiles_length = strlen(text);
    if (input->tiles_length > MAX_TILES)
        fail_at(reader, "more than 7 tiles");

    for (size_t i = 0; i < input->tiles_length; i++) {
        char character = text[i];
        if (character == JOKER)
            input->tiles[i] = (struct tile){JOKER, 0};
        else if (is_upper_letter(character))
            input->tiles[i] = (struct tile){character, weight_of(character)};
        else
            fail_at(reader, "tiles have to be A-Z or ?");
    }
}

/* A lowercase letter is a joker that was placed as the uppercase letter. */
static struct tile parse_board_tile(const struct line_reader *reader, char character) {
    if (character == '.')
        return (struct tile){EMPTY, 0};
    if (is_upper_letter(character))
        return (struct tile){character, weight_of(character)};
    if (is_lower_letter(character))
        return (struct tile){character - 'a' + 'A', 0};
    fail_at(reader, "board squares have to be '.', A-Z or a-z");
    return (struct tile){EMPTY, 0};
}

static void parse_board(struct line_reader *reader, struct board_state *board) {
    for (size_t y = 0; y < BOARD_SIZE; y++) {
        const char *row = read_line(reader);
        if (strlen(row) != BOARD_SIZE)
            fail_at(reader, "board rows have to be 15 characters long");
        for (size_t x = 0; x < BOARD_SIZE; x++)
            board->squares[x][y].solution = parse_board_tile(reader, row[x]);
    }
}

static void set_standard_multipliers(struct board_state *board) {
    for (size_t x = 0; x < BOARD_SIZE; x++)
        for (size_t y = 0; y < BOARD_SIZE; y++) {
            char type = MULTIPLIER_LAYOUT[y][x];
            board->squares[x][y].letter_multiplier = type == 'd' ? 2 : type == 't' ? 3 : 1;
            board->squares[x][y].word_multiplier = type == 'D' ? 2 : type == 'T' ? 3 : 1;
        }
}

//
// WORD LISTS
//

static char *read_file(const char *path, size_t *size) {
    FILE *file = open_file(path, "rb");
    char *characters = NULL;
    size_t capacity = 0;
    *size = 0;
    do {
        if (*size == capacity) {
            capacity = capacity ? 2 * capacity : 1 << 16;
            characters = realloc(characters, capacity);
            if (!characters)
                fail(path, "out of memory");
        }
        *size += fread(characters + *size, 1, capacity - *size, file);
    } while (!feof(file) && !ferror(file));

    if (ferror(file))
        fail(path, "cannot be read");
    fclose(file);
    return characters;
}

static size_t count_lines(const char *characters, size_t size) {
    size_t count = 1;
    for (size_t i = 0; i < size; i++)
        count += characters[i] == '\n';
    return count;
}

/* Empty lines are skipped, a line ending may be "\n" or "\r\n". */
static void split_words(const char *path, struct word_list_file *list) {
    list->words = allocate_array(count_lines(list->characters, list->size), sizeof *list->words);
    for (size_t start = 0, end = 0; start < list->size; start = end + 1) {
        end = start;
        while (end < list->size && list->characters[end] != '\n')
            end++;

        size_t length = end - start;
        if (length > 0 && list->characters[start + length - 1] == '\r')
            length--;
        if (length == 0)
            continue;

        for (size_t i = start; i < start + length; i++)
            if (!is_upper_letter(list->characters[i]))
                fail(path, "words have to consist of A-Z only");
        list->words[list->word_count++] = (struct stored_word){length, start};
    }
}

static void read_word_list(const char *directory, const char *name, struct word_list_file *list) {
    char path[PATH_SIZE];
    if (strlen(name) >= WORD_LIST_NAME_SIZE ||
        snprintf(path, sizeof path, "%s/%s.txt", directory, name) >= (int)sizeof path)
        fail(name, "word list name is too long");

    strcpy(list->name, name);
    list->characters = read_file(path, &list->size);
    split_words(path, list);
}

static size_t find_or_read_word_list(struct conversion *conversion, const char *name) {
    for (size_t i = 0; i < conversion->word_list_count; i++)
        if (strcmp(conversion->word_lists[i].name, name) == 0)
            return i;

    if (conversion->word_list_count == MAX_WORD_LISTS)
        fail(name, "too many different word lists");
    read_word_list(conversion->words_directory, name, &conversion->word_lists[conversion->word_list_count]);
    return conversion->word_list_count++;
}

static void parse_input(struct conversion *conversion, const char *path, struct stored_input *input) {
    struct line_reader reader = {open_file(path, "r"), path, 0, NULL, 0};
    copy_input_name(path, input->name);
    input->word_list_index = find_or_read_word_list(conversion, read_field(&reader, "words:"));
    parse_tiles(&reader, read_field(&reader, "tiles:"), input);
    read_field(&reader, "board:");
    parse_board(&reader, &input->state);
    set_standard_multipliers(&input->state);

    free(reader.line);
    fclose(reader.file);
}

//
// OUTPUT
//

static void write_all(FILE *file, const char *path, const void *data, size_t size) {
    if (fwrite(data, 1, size, file) != size)
        fail(path, "cannot be written");
}

/* Turns the offsets of the words from positions in their list into positions in the output file. */
static void assign_offsets(struct conversion *conversion, struct stored_header *header,
                           struct stored_word_list lists[MAX_WORD_LISTS]) {
    uint64_t offset = sizeof *header;
    header->input_count = conversion->input_count;
    header->inputs_offset = offset;
    offset += conversion->input_count * sizeof(struct stored_input);

    header->word_list_count = conversion->word_list_count;
    header->word_lists_offset = offset;
    offset += conversion->word_list_count * sizeof(struct stored_word_list);

    for (size_t i = 0; i < conversion->word_list_count; i++) {
        lists[i] = (struct stored_word_list){conversion->word_lists[i].word_count, offset};
        offset += conversion->word_lists[i].word_count * sizeof(struct stored_word);
    }
    for (size_t i = 0; i < conversion->word_list_count; i++) {
        struct word_list_file *list = &conversion->word_lists[i];
        for (size_t j = 0; j < list->word_count; j++)
            list->words[j].characters_offset += offset;
        offset += list->size;
    }
}

static void write_output(struct conversion *conversion, const char *path) {
    struct stored_header header;
    struct stored_word_list lists[MAX_WORD_LISTS];
    assign_offsets(conversion, &header, lists);

    FILE *file = open_file(path, "wb");
    write_all(file, path, &header, sizeof header);
    write_all(file, path, conversion->inputs, conversion->input_count * sizeof *conversion->inputs);
    write_all(file, path, lists, conversion->word_list_count * sizeof *lists);
    for (size_t i = 0; i < conversion->word_list_count; i++)
        write_all(file, path, conversion->word_lists[i].words,
                  conversion->word_lists[i].word_count * sizeof(struct stored_word));
    for (size_t i = 0; i < conversion->word_list_count; i++)
        write_all(file, path, conversion->word_lists[i].characters, conversion->word_lists[i].size);
    if (fclose(file) != 0)
        fail(path, "cannot be written");
}

/**
 * Converts the text inputs into one binary inputs file, see inputs_format.h.
 * Usage: convert <output file> <word list directory> <input file>...
 */
int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <output file> <word list directory> <input file>...\n", argv[0]);
        return EXIT_FAILURE;
    }

    struct conversion conversion = {.words_directory = argv[2], .input_count = argc - 3};
    conversion.inputs = allocate_array(conversion.input_count, sizeof *conversion.inputs);
    for (size_t i = 0; i < conversion.input_count; i++)
        parse_input(&conversion, argv[i + 3], &conversion.inputs[i]);

    write_output(&conversion, argv[1]);
    return EXIT_SUCCESS;
}
