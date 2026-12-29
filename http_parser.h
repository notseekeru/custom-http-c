#include "http_handle.h"

#ifndef HTTP_PARSER_H
#define HTTP_PARSER_H

int parse_headers(HashMapPair **headers, char **head);

int parse_params(char *target, HashMapPair **x, HashMapPair **y, HashMapPair **z);

#endif
