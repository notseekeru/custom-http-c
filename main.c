#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

const char* extract_path(const char *request_line) {
  while (*request_line != '\0') {
    if (*request_line == ' ') {
        printf("\n");
    } else {
        printf("%c", *request_line);
    }
    request_line++;
  }

  printf("\n");

  return NULL;
}

int main() {
  const char* request = "GET / HTTP/1.1\r\n";
  extract_path(request);
  return 0;
}
