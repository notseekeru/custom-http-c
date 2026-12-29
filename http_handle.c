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

int handle_request(int client_fd, char *request) {
  printf("\r\n");
  HttpRequest req = {0};
  int status = 0; // statuses for reusable error handling for my own functions

  char *raw_body = strstr(request, "\r\n\r\n");
  if (raw_body != NULL) {
    *raw_body = '\0';
    raw_body = raw_body + 4;
  } else {
    raw_body = "";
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
    goto error;
  }

  req.request_target = hashmap_pair_create("request_target", request_line_parts[1]);
  if (req.request_target == NULL) {
    goto error;
  }

  req.protocol = hashmap_pair_create("protocol", request_line_parts[2]);
  if (req.protocol == NULL) {
    goto error;
  }

  req.body = hashmap_pair_create("body", raw_body);
  if (req.body == NULL) {
    goto error;
  }

  // headers
  status = parse_headers(req.headers, head);
  if (status == 1) {
    send_msg(client_fd, .code = "400", .phrase = "Bad Request", .close_conn = 1);
    goto error;
  }

  char *connection_header = get_header(req.headers, "Connection");
  int is_close_conn = (connection_header != NULL && strcmp(connection_header, "close") == 0);

  // query params
  char target_copy[256];
  strcpy(target_copy, req.request_target->value);

  if (strstr(target_copy, "?") != NULL) {
    status = parse_params(target_copy, &req.path, &req.query, req.params);
    if (status == 1) {
      send_msg(client_fd, .code = "500", .phrase = "Internal Server Error", .close_conn = 1);
      goto error;
    }
  } else {
    req.path = hashmap_pair_create("req.path", request_line_parts[1]);
    if (req.path == NULL) {
      send_msg(client_fd, .code = "500", .phrase = "Internal Server Error", .close_conn = 1);
      goto error;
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
        send_msg(client_fd, .code = "405", .phrase = "Method Not Allowed", .close_conn = 1);
        goto error;
      }
    }
    send_msg(client_fd, .code = "501", .phrase = "Not Implemented", .body = "Method is not implemented", .close_conn = 1);
    goto error;
  }

  if (strcmp(req.protocol->value, "HTTP/1.1") != 0) { // checks the protocol if its http1.1
    send_msg(client_fd, .code = "505", .phrase = "HTTP Version Not Supported", .body = "Only HTTP/1.1 is supported", .close_conn = 1);
    goto error;
  }

  int is_options_star = (strcmp(req.method->value, "OPTIONS") == 0 && strcmp(req.path->value, "*") == 0);
  if (req.path->value[0] != '/' && !is_options_star) { // checks for the "/" or the "*" prefix if path is unknown
    send_msg(client_fd, .code = "400", .phrase = "Bad Request", .body = "Path is unknown", .close_conn = 1);
    goto error;
  }

  char *content_length = get_header(req.headers, "Content-Length");
  if (content_length != NULL && strtoul(content_length, NULL, 10) != strlen(req.body->value)) {
    send_msg(client_fd, .code = "400", .phrase = "Bad Request", .body = "Client Content length not matched", .close_conn = 1);
    goto error;
  }

  // routing
  handle_route(client_fd, req.method->value, req.path->value, req.body->value, is_close_conn);
  status = 0;
  goto cleanup;

error:
  status = 1;

cleanup:
  hashmap_pair_free(req.body);
  hashmap_pair_free(req.method);
  hashmap_pair_free(req.request_target);
  hashmap_pair_free(req.protocol);
  hashmap_pair_free(req.path);
  hashmap_pair_free(req.query);
  for (size_t i = 0; i < 64; i++) {
    if (req.params[i] != NULL) {
      hashmap_pair_free(req.params[i]);
    }
    if (req.headers[i] != NULL) {
      hashmap_pair_free(req.headers[i]);
    }
  }

  return status;
}
