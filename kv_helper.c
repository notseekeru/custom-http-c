typedef struct {
    char *key;
    char *value;
} KVPair;

KVPair *kv_helper(char *key_source, char *value_source) {
    KVPair *pair = malloc(sizeof(KVPair));

    if (pair == NULL)
        return NULL;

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

void free_kv_pair(KVPair *pair) {
    if (pair != NULL) {
        if (pair->key != NULL) {
            free(pair->key);
        }
        if (pair->value != NULL) {
            free(pair->value);
        }
        free(pair);
    }
}
