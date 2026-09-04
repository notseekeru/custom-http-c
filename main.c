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
  char request[] = "GET / HTTP/1.1\r\n"; // mutated
  char* result[64] = {0};
  split(request, ' ', result);
  fwrite(request, 1, sizeof(request), stdout);

  for (int i = 0; i <= 2; i++){
    printf("%s", result[i]);
  }

  return 0;
}
