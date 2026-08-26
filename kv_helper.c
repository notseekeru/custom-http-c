// kv_helper.c
// This file contains a helper function to create a key-value pair structure.
// The function allocates memory for the structure and its members, and copies the provided key and value strings into the allocated memory.
// Usage: for simple key-value storage or passing around key-value pairs like a hashmap entry.

typedef struct {
    char *key;
    char *value;
} KVPair;

KVPair *kv_helper(char *key_source, char *value_source) {
    KVPair *pair = malloc(sizeof(KVPair));

    if (pair == NULL) return NULL;

    pair->key = malloc(strlen(key_source) + 1);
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

    strcpy(pair->key, key_source);
    strcpy(pair->value, value_source);

    return pair;
}

// -- Example usage of kv_helper function --
// KVPair *my_pair = kv_helper("Content-Type", "application/json");

// if (my_pair == NULL) return -1;

// printf("Key: %s\n", my_pair->key);
// printf("Value: %s\n", my_pair->value);

// free(my_pair->key);
// free(my_pair->value);
// free(my_pair);
