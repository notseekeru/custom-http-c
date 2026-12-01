#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kv_helper.c"
#include "split.c"

KVPair kvListForQueryParameters[64] = {0};

int main() {
  char request[] = "GET /index.html?param1=value1&param2=value2 HTTP/1.1\r\n"; // mutated
  char request2[] = "GET /index.html?param1=value1 HTTP/1.1\r\n"; // mutated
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

  if (strcmp(protocol->value, "HTTP/1.1") == 0) {
    printf("Protocol is HTTP/1.1\n");
  } else {
    printf("Protocol is unknown, only HTTP/1.1 is supported\n");
  }

  KVPair kvListForQueryParameters[64] = {0};

  if (strstr(endpoint->value, "?") != NULL) {
    char* queryString[64] = {0};
    char* queryParameter[64] = {0};

    split(endpoint->value, '?', queryString);

  if (strcmp(queryString[0], "/index.html") == 0) {
    printf("Endpoint is /index.html\n");
  } else {
    printf("Endpoint is unknown\n");
  }
    KVPair *queryStringKV = kv_helper("queryStringKV", queryString[1]);
    printf("queryStringKV: %s\n", queryStringKV->value);

    if (queryStringKV->value != NULL && *queryStringKV->value != '\0') {

      split(queryString[1], '&', queryParameter);

      for (int i = 0; i < 64 && queryParameter[i] != NULL; i++) {
        kvListForQueryParameters[i] = *kv_helper("queryParameter", queryParameter[i]);
        printf("queryParameter %d: %s\n", i, kvListForQueryParameters[i].value);
      }

      if (strstr(kvListForQueryParameters[0].value, "=") != NULL) {
        for (int i = 0; i < 64 && kvListForQueryParameters[i].value != NULL; i++) {
          char* parameterPairBuffer[64] = {0};
          split(kvListForQueryParameters[i].value, '=', parameterPairBuffer);
          kvListForQueryParameters[i] = *kv_helper(parameterPairBuffer[0], parameterPairBuffer[1]);
          printf("Param %d -> Key: %s | Value: %s\n", i, kvListForQueryParameters[i].key, kvListForQueryParameters[i].value);
        }
      }
    }
  }

  free(method);
  free(endpoint);
  free(protocol);
  for (int i = 0; i < 64 && kvListForQueryParameters[i].key != NULL; i++) {
    free(kvListForQueryParameters[i].key);
    free(kvListForQueryParameters[i].value);
  }

  return 0;
}
