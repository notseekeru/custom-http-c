#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include "hashmap.h"
#include "routing.h"
#include "split.h"
#include "http_message.h"

int main() {
  char request[] = // rfc compliant request
      "HEAD /file.json HTTP/1.1\r\n"
      "Host: localhost:8080\r\n"
      "User-Agent: CustomClient/1.0\r\n"
      "Accept: application/json\r\n"
      "Content-Type: application/json; charset=utf-8\r\n"
      "Content-Length: 49\r\n"
      "Connection: close\r\n"
      "\r\n"
      "{\"username\":\"jdoe\",\"email\":\"johndoe@example.com\"}";

  printf("\r\n");

  char *body_start = strstr(request, "\r\n\r\n");
  char *raw_body = NULL;

  if (body_start != NULL) {
    *body_start = '\0';
    raw_body = body_start + 4;
  }

  char *head[64] = {0};
  split(request, '\n', head);

  char *line_parts[64] = {0};
  split(head[0], ' ', line_parts);

  if (line_parts[2] != NULL) {
    line_parts[2][strcspn(line_parts[2], "\r")] = '\0'; // truncated the n'th character and the rest of the string after it
  }

  HashMapPair *method = hashmap_pair_create("method", line_parts[0]);
  if (method == NULL) return 1;

  HashMapPair *request_target = hashmap_pair_create("request_target", line_parts[1]);
  if (request_target == NULL) return 1;

  HashMapPair *protocol = hashmap_pair_create("protocol", line_parts[2]);
  if (protocol == NULL) return 1;

  HashMapPair *body = hashmap_pair_create("body", raw_body);
  if (body == NULL) return 1;

  // headers
  HashMapPair *headers[64] = {0};

  for (size_t i = 1; i < 64 && head[i] != NULL; i++) { // start from 1 to skip the request line
    head[i][strcspn(head[i], "\r")] = '\0';

    char *header_parts[64] = {0};
    char *value = strchr(head[i], ':');

    if (value != NULL) {
      *value = '\0'; // overwrite the colon with a null terminator
      header_parts[0] = head[i];
      header_parts[1] = value + 1; // move past the colon address byte to get the value part of the header
      header_parts[1] += strspn(header_parts[1], " ");
      headers[i - 1] = hashmap_pair_create(header_parts[0], header_parts[1]);
    }
  }

  char *connection_header = get_header(headers, "Connection");
  int is_close_conn = (connection_header != NULL && strcmp(connection_header, "close") == 0);

  HashMapPair *parsed_params[64] = {0};
  HashMapPair *path = NULL;
  HashMapPair *raw_query = NULL;

  // query params
  if (strstr(request_target->value, "?") != NULL) {
    char *target_parts[64] = {0};
    char *raw_params[64] = {0};

    char target_copy[256];
    strcpy(target_copy, request_target->value);

    split(target_copy, '?', target_parts);

    path = hashmap_pair_create("path", target_parts[0]);
    if (path == NULL) return 1;

    raw_query = hashmap_pair_create("raw_query", target_parts[1]);
    if (raw_query == NULL) return 1;

    if (raw_query->value != NULL && *raw_query->value != '\0') {

      split(target_parts[1], '&', raw_params);

      if (strstr(raw_params[0], "=") != NULL) {
        for (int i = 0; i < 64 && raw_params[i] != NULL; i++) {
          char *param_parts[64] = {0};
          split(raw_params[i], '=', param_parts);

          parsed_params[i] = hashmap_pair_create(param_parts[0], param_parts[1]);
        }
      }
    }
  } else {
    path = hashmap_pair_create("path", line_parts[1]);
    if (path == NULL) return 1;
  }

  // validate
  char *not_implemented_methods[] = {
      "PUT",
      "DELETE",
      "CONNECT",
      "TRACE",
      "PATCH",
      NULL};

  if ((strcmp(method->value, "GET") != 0) && (strcmp(method->value, "POST") != 0) && (strcmp(method->value, "HEAD") != 0) && (strcmp(method->value, "OPTIONS") != 0)) {
    for (int i = 0; not_implemented_methods[i] != NULL; i++) {
      if (!strcmp(method->value, not_implemented_methods[i])) { // if it found it
        send_msg(.code = "405", .phrase = "Method Not Allowed", .close_conn = 1);
        goto cleanup;
      }
    }
    send_msg(.code = "501", .phrase = "Not Implemented", .body = "Method is not implemented", .close_conn = 1);
    goto cleanup;
  }

  if (strcmp(protocol->value, "HTTP/1.1") != 0) {
    fprintf(stderr, "ERR: Protocol is unknown: %s. only HTTP/1.1 is supported\n", protocol->value);
    send_msg(.code = "505", .phrase = "HTTP Version Not Supported", .body = "Only HTTP/1.1 is supported", .close_conn = 1);
    goto cleanup;
  }

  if (strncmp(path->value, "/", 1) != 0 && !(strcmp(method->value, "OPTIONS") == 0 && strcmp(path->value, "*") == 0)) {
    printf("WARN: path is unknown: %s\n", path->value);
    send_msg(.code = "400", .phrase = "Bad Request", .body = "Path is unknown", .close_conn = 1);
    goto cleanup;
  }

  char *content_length = get_header(headers, "Content-Length");
  if (content_length != NULL && strtoul(content_length, NULL, 10) != strlen(body->value)) {
    printf("ERR: Client Content length not matched\n");
    send_msg(.code = "400", .phrase = "Bad Request", .body = "Client Content length not matched", .close_conn = 1);
    goto cleanup;
  }

  // routing
  handle_route(method->value, path->value, body->value, is_close_conn);

cleanup:
  hashmap_pair_free(body);
  hashmap_pair_free(method);
  hashmap_pair_free(request_target);
  hashmap_pair_free(protocol);
  hashmap_pair_free(path);
  hashmap_pair_free(raw_query);
  for (int i = 0; i < 64; i++) {
    if (parsed_params[i] != NULL) {
      free(parsed_params[i]->key);
      free(parsed_params[i]->value);
      free(parsed_params[i]);
    }
    if (headers[i] != NULL) {
      free(headers[i]->key);
      free(headers[i]->value);
      free(headers[i]);
    }
  }

  return 0;
}
