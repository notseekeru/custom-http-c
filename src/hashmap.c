#include "hashmap.h"
#include <stdlib.h>
#include <string.h>

#define MAX_HEADERS 64

HashMapPair *hashmap_pair_create(char *key_source, char *value_source) {
  HashMapPair *pair = malloc(sizeof(HashMapPair));

  if (pair == NULL) {
    return NULL;
  }

  pair->key = malloc(strlen(key_source) + 1); // +1 for null terminator
  if (pair->key == NULL) {
    free(pair);
    return NULL;
  }

  pair->value = malloc(strlen(value_source) + 1);
  if (pair->value == NULL) {
    free(pair->key);
    free(pair);
    return NULL;
  }

  strcpy(pair->key, key_source);     // key_source is a string, so we can use strcpy
  strcpy(pair->value, value_source); // value_source is a string, so we can use strcpy

  return pair;
}

void hashmap_pair_free(HashMapPair *pair) {
  if (pair == NULL) {
    return;
  }

  if (pair->key != NULL) {
    free(pair->key);
  }
  if (pair->value != NULL) {
    free(pair->value);
  }
  free(pair);
}

char *get_header(HashMapPair **headers, const char *key) {
  if (headers == NULL || key == NULL) {
    return NULL;
  }

  for (size_t i = 0; i < MAX_HEADERS && headers[i] != NULL; i++) {
    if (strcasecmp(headers[i]->key, key) == 0) {
      return headers[i]->value;
    }
  }
  return NULL;
}
