#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kv_helper.c"

int split(char *str, char delim, char *result[]) {
  int count = 0;
  result[count] = str;
  count++;

  for (int i = 0; str[i] != '\0'; i++) {
      if (str[i] == delim) {
          str[i] = '\0'; // overwrite the delimiter with NULL TERMINATOR
          result[count] = &str[i + 1];
          count++;
      }
  }
  return count;
}

int main() {
  char request[] = "GET /index.html HTTP/1.1\r\n"; // mutated
  char* result[64] = {0};
  split(request, ' ', result);
  fwrite(request, 1, sizeof(request), stdout);
  fwrite(result[0], 1, strlen(result[0]), stdout);
  fwrite("\n", 1, 1, stdout);
  fwrite("\n", 1, 1, stdout);

  KVPair *item = kv_helper("method", result[0]);
  if (item == NULL) return 1;

  printf("%s: %s\n", item->key, item->value);

  if (strcmp(item->value, "GET") == 0) {
    printf("Method is GET\n");
  } else if (strcmp(item->value, "POST") == 0) {
    printf("Method is POST\n");
  } else {
    printf("Method is unknown\n");
  }

  free(item);

  return 0;
}
