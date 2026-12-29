#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "hashmap.h"
#include "split.h"
#include "http_parser.h"
#include "http_handle.h"

int parse_headers(HashMapPair **headers, char **head) {
  for (size_t i = 1; i < 64 && head[i] != NULL; i++) { // start from 1 to skip the request line
    head[i][strcspn(head[i], "\r")] = '\0';

    char *header_parts[64] = {0};
    char *value = strchr(head[i], ':'); // puts the address of where ":" is located
    if (value == NULL) {
      return 1;
    }

    *value = '\0'; // overwrite the colon with a null terminator
    header_parts[0] = head[i];
    header_parts[1] = value + 1; // move past the colon address byte to get the value part of the header
    header_parts[1] += strspn(header_parts[1], " ");
    headers[i - 1] = hashmap_pair_create(header_parts[0], header_parts[1]);
  }
  return 0;
}

int parse_params(char *target, HashMapPair **x, HashMapPair **y, HashMapPair **z) {
  char *target_parts[64] = {0};
  char *raw_params[64] = {0};

  split(target, '?', target_parts);

  *x = hashmap_pair_create("path", target_parts[0]);
  if (*x == NULL) {
    return 1;
  }

  *y = hashmap_pair_create("query", target_parts[1]);
  if (*y == NULL) {
    return 1;
  }

  if ((*y)->value != NULL && *(*y)->value != '\0') {
    split(target_parts[1], '&', raw_params);

    if (strstr(raw_params[0], "=") != NULL) {
      for (size_t i = 0; i < 64 && raw_params[i] != NULL; i++) {
        char *param_parts[64] = {0};
        split(raw_params[i], '=', param_parts);

        z[i] = hashmap_pair_create(param_parts[0], param_parts[1]);
      }
    }
  }

  return 0;
}
