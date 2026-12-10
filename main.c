#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kv_helper.c"
#include "split.c"

KVPair parsed_params[64] = {0};

int main() {
  char request[] =
    "POST /api/v1/users HTTP/1.1\r\n"
    "Host: api.example.com\r\n"
    "User-Agent: CustomClient/1.0\r\n"
    "Accept: application/json\r\n"
    "Content-Type: application/json; charset=utf-8\r\n"
    "Content-Length: 46\r\n"
    "Connection: close\r\n"
    "\r\n"
    "{\"username\":\"jdoe\",\"email\":\"jdoe@example.com\"}";

  char *line_parts[64] = {0};
  split(request, ' ', line_parts);
  fwrite("\r\n", 1, 2, stdout);
  line_parts[2][strcspn(line_parts[2], "\r\n")] = '\0'; // truncated the 8th character and the rest of the string after it
  fwrite(request, 1, sizeof(request), stdout);

  KVPair *method = kv_helper("method", line_parts[0]);
  if (method == NULL) return 1;

  KVPair *request_target = kv_helper("request_target", line_parts[1]);
  if (request_target == NULL) return 1;

  KVPair *protocol = kv_helper("protocol", line_parts[2]);
  if (protocol == NULL) return 1;

  if (strcmp(method->value, "GET") == 0) {
    printf("INFO: Method is GET\n");
  } else if (strcmp(method->value, "POST") == 0) {
    printf("INFO: Method is POST\n");
  } else {
    printf("ERR: Method is unknown\n");
  }

  if (strcmp(protocol->value, "HTTP/1.1") == 0) {
    printf("INFO: Protocol is HTTP/1.1\n");
  } else {
    printf("ERR: Protocol is unknown, only HTTP/1.1 is supported\n");
  }

  KVPair *path = NULL;
  KVPair *raw_query = NULL;

  if (strstr(request_target->value, "?") != NULL) {
    char *target_parts[64] = {0};
    char *raw_params[64] = {0};

    split(request_target->value, '?', target_parts);

    KVPair *path = kv_helper("path", target_parts[0]);
    if (path == NULL) return 1;

    if (strcmp(path->value, "/index.html") == 0) {
      printf("INFO: path is /index.html\n");
    } else {
      printf("ERR: path is unknown\n");
    }

    KVPair *raw_query = kv_helper("raw_query", target_parts[1]);

    if (raw_query->value != NULL && *raw_query->value != '\0') {

      split(target_parts[1], '&', raw_params);

      if (strstr(raw_params[0], "=") != NULL) {
        for (int i = 0; i < 64 && raw_params[i] != NULL; i++) {
          char *param_parts[64] = {0};
          split(raw_params[i], '=', param_parts);

          parsed_params[i] = *kv_helper(param_parts[0], param_parts[1]);
        }
      }
    }
  }

  free(method);
  free(request_target);
  free(protocol);
  if (path != NULL) free(path);
  if (raw_query != NULL) free(raw_query);
  for (int i = 0; i < 64; i++) {
    if (parsed_params[i].key != NULL) {
      free(parsed_params[i].key);
      free(parsed_params[i].value);
    }
  }

  return 0;
}
