#ifndef PARSER_H
#define PARSER_H
#include <stddef.h>
#include "headers.h"

char *read_json_file(const char *filename);
Pair *parse_pairs(const char *str, size_t *out_count);
#endif
