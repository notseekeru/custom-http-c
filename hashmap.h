#ifndef HASHMAP_H
#define HASHMAP_H

typedef struct {
    char *key;
    char *value;
} HashMapPair;

HashMapPair *hashmap_pair_create(char *key_source, char *value_source);

void hashmap_pair_free(HashMapPair *pair);

char *get_header(HashMapPair **headers, const char *key);

#endif
