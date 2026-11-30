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
  char request2[] = "GET /index.html?param1=value1&param2=value2 HTTP/1.1\r\n"; // mutated
  char request[] = "GET /index.html?param1=value1 HTTP/1.1\r\n"; // mutated
  char* result[64] = {0};
  split(request, ' ', result);
  result[2][strcspn(result[2], "\r\n")] = '\0';
  fwrite(request, 1, sizeof(request), stdout);

  KVPair *method = kv_helper("method", result[0]);
  if (method == NULL) return 1;
  KVPair *endpoint = kv_helper("endpoint", result[1]);
  if (endpoint == NULL) return 1;
  KVPair *protocol = kv_helper("protocol", result[2]);
  if (protocol == NULL) return 1;

  if (strcmp(method->value, "GET") == 0) {
    printf("Method is GET\n");
  } else if (strcmp(method->value, "POST") == 0) {
    printf("Method is POST\n");
  } else {
    printf("Method is unknown\n");
  }

  if (strcmp(endpoint->value, "/index.html") == 0) {
    printf("Endpoint is /index.html\n");
  } else {
    printf("Endpoint is unknown\n");
  }

  if (strcmp(protocol->value, "HTTP/1.1") == 0) {
    printf("Protocol is HTTP/1.1\n");
  } else {
    printf("Protocol is unknown, only HTTP/1.1 is supported\n");
  }

  if (strstr(endpoint->value, "?") != NULL) {
    char* queryString[64] = {0};
    char* queryParameter[64] = {0};
    char* parameterKeyValue[64] = {0};

    split(endpoint->value, '?', queryString);

    for (int i = 0; i < 64 && queryString[i] != NULL; i++) {
      printf("queryString %d: %s\n", i, queryString[i]);
    }

    if (queryString[1] != NULL && queryString[1][0] != '\0') {

    split(queryString[1], '&', queryParameter);
    for (int i = 0; i < 64 && queryParameter[i] != NULL; i++) {
      printf("queryParameter %d: %s\n", i, queryParameter[i]);
    }

    if (strstr(queryParameter[0], "=") != NULL) {
      for (int i = 0; i < 64 && queryParameter[i] != NULL; i++) {
        split(queryParameter[i], '=', parameterKeyValue);
        printf("Param %d -> Key: %s | Value: %s\n", i, parameterKeyValue[0], parameterKeyValue[1]);
      }
    }
    }
  }

  free(method);
  free(endpoint);
  free(protocol);

  return 0;
}
