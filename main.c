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

const char* splitter(const char *split_string) {
  // can allocate 255 chars becuz of null terminator
  char temp_key[256] = {0};
  char temp_value[256] = {0};
  KVPair *pairs_array[100];
  int index = 0;
  int space_count = 0;

  while (*split_string != '\0') {
    if (*split_string == ' ') {
      sprintf(temp_key, "%d", space_count);
      pairs_array[space_count] = kv_helper(temp_key, temp_value);

      printf("Key: %s, Value: %s\n", pairs_array[space_count]->key, pairs_array[space_count]->value);

      space_count++;
    }

    temp_key[space_count] = *temp_value;
    temp_value[index] = *split_string;

    split_string++; // Move to the next pointer character in the input string
    index++;
  }

  temp_value[index] = '\0'; // Null-terminate the string

  return NULL;
}

int main() {
  const char* request = "GET / HTTP/1.1\r\n";
  splitter(request);

  return 0;
}
