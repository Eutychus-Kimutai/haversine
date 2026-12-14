#include "headers.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Create a buffer to hold the JSON string from file cluster_pairs.json
// Read the JSON string from the file and parse it into an array of Pair structs
char *read_json_file(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Failed to open file: %s\n", filename);
        exit(EXIT_FAILURE);
    }
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);
    char *buffer = malloc(length + 1);
    if (!buffer) {
        fprintf(stderr, "Failed to allocate memory for file buffer\n");
        fclose(file);
        exit(EXIT_FAILURE);
    }
    fread(buffer, 1, length, file);
    buffer[length] = '\0';
    fclose(file);
    return buffer;
}

void skip_ws(const char **str) {
    while (**str == ' ' || **str == '\t' || **str == '\n' || **str == '\r') {
        (*str)++;
    }
}

void expect_char(const char **str, char expected) {
    skip_ws(str);
    if (strcmp(*str, "\0") == 0 || **str != expected) {
        fprintf(stderr, "Expected '%c' but found end of string\n", expected);
        exit(EXIT_FAILURE);
    }
    (*str)++;
}

void expect_key(const char **str, const char *key) {
    skip_ws(str);
    expect_char(str, '"');
    const char *start = *str;
    while (**str != '"' && **str != '\0') {
        (*str)++;
    }
    if (**str == '\0') {
        fprintf(stderr, "Expected closing '\"' for key but found end of string\n");
        exit(EXIT_FAILURE);
    }

    size_t len = (size_t)(*str - start);
    if (len != strlen(key) || memcmp(start, key, len) != 0) {
        fprintf(stderr, "Expected key \"%s\" but found \"%.*s\"\n", key, (int)len, start);
        exit(EXIT_FAILURE);
    }
    (*str)++; // Skip closing quote
    expect_char(str, ':');
}

double parse_number(const char **str) {
    skip_ws(str);
    char *endptr;
    double result = strtod(*str, &endptr);
    if (endptr == *str) {
        fprintf(stderr, "Expected an integer but found \"%.20s\"\n", *str);
        exit(EXIT_FAILURE);
        return -1;
    }
    *str = endptr; // Move the pointer forward to the end of the parsed number
    return result;
}

Pair parse_pair(const char **str) {
    Pair pair;
    expect_char(str, '{');
    expect_key(str, "x0");
    pair.x0 = parse_number(str);
    expect_char(str, ',');
    expect_key(str, "y0");
    pair.y0 = parse_number(str);
    expect_char(str, ',');
    expect_key(str, "x1");
    pair.x1 = parse_number(str);
    expect_char(str, ',');
    expect_key(str, "y1");
    pair.y1 = parse_number(str);
    expect_char(str, '}');
    return pair;
}

Pair *parse_pairs(const char *str, size_t *out_count) {
    skip_ws(&str);
    expect_char(&str, '{');
    expect_key(&str, "pairs");
    skip_ws(&str);
    expect_char(&str, '[');

    size_t capacity = 4;
    size_t count = 0;
    Pair *pairs = malloc(capacity * sizeof(Pair));
    if (!pairs) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    skip_ws(&str);
    if (*str != ']') {

        while (1) {

            if (count >= capacity) {
                capacity *= 2;
                Pair *new_pairs = realloc(pairs, capacity * sizeof(Pair));
                if (!new_pairs) {
                    fprintf(stderr, "Memory allocation failed\n");
                    free(pairs);
                    exit(EXIT_FAILURE);
                }
                pairs = new_pairs;
            }
            pairs[count++] = parse_pair(&str);
            skip_ws(&str);
            if (*str != ',') {
                break;
            }
            (str)++; // Skip the comma
        }
    }
    expect_char(&str, ']');
    expect_char(&str, '}');
    skip_ws(&str);
    if (*str != '\0') {
        fprintf(stderr, "Unexpected characters after JSON object: \"%.20s\"\n", str);
        exit(EXIT_FAILURE);
    }
    *out_count = count;
    return pairs; // caller is responsible for freeing the memory
}
