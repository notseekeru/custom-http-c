#include "http_handle.h"
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hashmap.h"
#include "routing.h"
#include "split.h"
#include "http_message.h"
#include "http_parser.h"

int handle_request(char *request) {
  printf("\r\n");
  HttpRequest req = {0};

  char *raw_body = strstr(request, "\r\n\r\n");
  if (raw_body != NULL) {
    *raw_body = '\0';
    raw_body = raw_body + 4;
  }

  char *head[64] = {0};
  split(request, '\n', head);

  char *request_line_parts[64] = {0};
  split(head[0], ' ', request_line_parts);

  if (request_line_parts[2] != NULL) {
    request_line_parts[2][strcspn(request_line_parts[2], "\r")] = '\0'; // truncated the n'th character and the rest of the string after it
  }

  req.method = hashmap_pair_create("method", request_line_parts[0]);
  if (req.method == NULL) {
    return 1;
  }

  req.request_target = hashmap_pair_create("request_target", request_line_parts[1]);
  if (req.request_target == NULL) {
    return 1;
  }

  req.protocol = hashmap_pair_create("protocol", request_line_parts[2]);
  if (req.protocol == NULL) {
    return 1;
  }

  req.body = hashmap_pair_create("body", raw_body);
  if (req.body == NULL) {
    return 1;
  }

  // headers
  int status = parse_headers(req.headers, head);
  if (status == 1) {
    send_msg(.code = "400", .phrase = "Bad Request", .close_conn = 1);
    return 1;
  }

  char *connection_header = get_header(req.headers, "Connection");
  int is_close_conn = (connection_header != NULL && strcmp(connection_header, "close") == 0);

  // query params
  HashMapPair *parsed_params[64] = {0};
  HashMapPair *path = NULL;
  HashMapPair *query = NULL;
  char target_copy[256];
  strcpy(target_copy, req.request_target->value);

  if (strstr(target_copy, "?") != NULL) {
    char *target_parts[64] = {0};
    char *raw_params[64] = {0};

    split(target_copy, '?', target_parts);

    path = hashmap_pair_create("path", target_parts[0]);
    if (path == NULL) {
      return 1;
    }

    query = hashmap_pair_create("query", target_parts[1]);
    if (query == NULL) {
      return 1;
    }

    if (query->value != NULL && *query->value != '\0') {

      split(target_parts[1], '&', raw_params);

      if (strstr(raw_params[0], "=") != NULL) {
        for (size_t i = 0; i < 64 && raw_params[i] != NULL; i++) {
          char *param_parts[64] = {0};
          split(raw_params[i], '=', param_parts);

          parsed_params[i] = hashmap_pair_create(param_parts[0], param_parts[1]);
        }
      }
    }
  } else {
    path = hashmap_pair_create("path", request_line_parts[1]);
    if (path == NULL) {
      return 1;
    }
  }

  // validate
  char *not_implemented_methods[] = {
      "PUT",
      "DELETE",
      "CONNECT",
      "TRACE",
      "PATCH",
      NULL};

  if ((strcmp(req.method->value, "GET") != 0) && (strcmp(req.method->value, "POST") != 0) && (strcmp(req.method->value, "HEAD") != 0) && (strcmp(req.method->value, "OPTIONS") != 0)) {
    for (size_t i = 0; not_implemented_methods[i] != NULL; i++) {
      if (strcmp(req.method->value, not_implemented_methods[i]) == 0) { // if it found it
        send_msg(.code = "405", .phrase = "Method Not Allowed", .close_conn = 1);
        goto cleanup;
      }
    }
    send_msg(.code = "501", .phrase = "Not Implemented", .body = "Method is not implemented", .close_conn = 1);
    goto cleanup;
  }

  if (strcmp(req.protocol->value, "HTTP/1.1") != 0) { // checks the protocol if its http1.1
    send_msg(.code = "505", .phrase = "HTTP Version Not Supported", .body = "Only HTTP/1.1 is supported", .close_conn = 1);
    goto cleanup;
  }

  int is_options_star = (strcmp(req.method->value, "OPTIONS") == 0 && strcmp(path->value, "*") == 0);
  if (path->value[0] != '/' && !is_options_star) { // checks for the "/" or the "*" prefix if path is unknown
    send_msg(.code = "400", .phrase = "Bad Request", .body = "Path is unknown", .close_conn = 1);
    goto cleanup;
  }

  char *content_length = get_header(req.headers, "Content-Length");
  if (content_length != NULL && strtoul(content_length, NULL, 10) != strlen(req.body->value)) {
    send_msg(.code = "400", .phrase = "Bad Request", .body = "Client Content length not matched", .close_conn = 1);
    goto cleanup;
  }

  // routing
  handle_route(req.method->value, path->value, req.body->value, is_close_conn);

cleanup:
  hashmap_pair_free(req.body);
  hashmap_pair_free(req.method);
  hashmap_pair_free(req.request_target);
  hashmap_pair_free(req.protocol);
  hashmap_pair_free(path);
  hashmap_pair_free(query);
  for (size_t i = 0; i < 64; i++) {
    if (parsed_params[i] != NULL) {
      hashmap_pair_free(parsed_params[i]);
    }
    if (req.headers[i] != NULL) {
      hashmap_pair_free(req.headers[i]);
    }
  }

  return 0;
}
