#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include "hashmap.h"
#include "split.h"
#include "http_message.h"

int main() {
  char request[] = // rfc compliant request
      "GET /file.json HTTP/1.1\r\n"
      "Host: localhost:8080\r\n"
      "User-Agent: CustomClient/1.0\r\n"
      "Accept: application/json\r\n"
      "Content-Type: application/json; charset=utf-8\r\n"
      "Content-Length: 49\r\n"
      "Connection: close\r\n"
      "\r\n"
      "{\"username\":\"jdoe\",\"email\":\"johndoe@example.com\"}";

  printf("\r\n");

  char *request_parts[64] = {0};
  split(request, '\n', request_parts);

  char *head[64] = {0};
  char *raw_body[64] = {0};

  for (size_t i = 0; i < 64 && request_parts[i] != NULL; i++) {
    if (strcmp(request_parts[i], "\r")) {
      head[i] = request_parts[i];
    } else {
      i += 1;
      if (request_parts[i] != NULL) {
        raw_body[0] = request_parts[i];
      }

      break;
    }
  }

  char *request_line[64] = {0};
  request_line[0] = head[0];

  char *line_parts[64] = {0};
  split(*request_line, ' ', line_parts);

  if (line_parts[2] != NULL) {
    line_parts[2][strcspn(line_parts[2], "\r")] = '\0'; // truncated the n'th character and the rest of the string after it
  }

  HashMapPair *method = hashmap_pair_create("method", line_parts[0]);
  if (method == NULL) return 1;

  HashMapPair *request_target = hashmap_pair_create("request_target", line_parts[1]);
  if (request_target == NULL) return 1;

  HashMapPair *protocol = hashmap_pair_create("protocol", line_parts[2]);
  if (protocol == NULL) return 1;

  HashMapPair *headers[64] = {0};

  // headers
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

  char *conn_header = get_header(headers, "Connection");
  int close_conn = (conn_header != NULL && strcmp(conn_header, "close") == 0);

  HashMapPair *parsed_params[64] = {0};
  HashMapPair *path = NULL;
  HashMapPair *raw_query = NULL;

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

  HashMapPair *body = hashmap_pair_create("body", raw_body[0]);
  if (body == NULL) return 1;

  char filename[1024];
  snprintf(filename, sizeof(filename), "app/%s", path->value);

  // validate
  if ((strcmp(method->value, "GET") != 0) && (strcmp(method->value, "POST") != 0)) {
    fprintf(stderr, "ERR: Method is unknown: %s\n", method->value);
    message("405", "Method Not Allowed", "Method is unknown", 1);
    goto cleanup;
  }

  if (strcmp(protocol->value, "HTTP/1.1") != 0) {
    fprintf(stderr, "ERR: Protocol is unknown: %s. only HTTP/1.1 is supported\n", protocol->value);
    message("505", "HTTP Version Not Supported", "Only HTTP/1.1 is supported", 1);
    goto cleanup;
  }

  if (strncmp(path->value, "/", 1) != 0) {
    printf("WARN: path is unknown: %s\n", path->value);
    message("400", "Bad Request", "Path is unknown", 1);
    goto cleanup;
  }

  char *content_length = get_header(headers, "Content-Length");
  if (content_length != NULL && strtoul(content_length, NULL, 10) != strlen(body->value)) {
    printf("ERR: Client Content length not matched\n");
    message("400", "Bad Request", "Client Content length not matched", 1);
    goto cleanup;
  }

  // routing
  if (strcmp(method->value, "GET") == 0) {
    int fd = open(filename, O_RDONLY, 0644);

    if (fd == -1) {
      perror("ERR: couldn't open file");
      message("404", "Not Found", "couldn't open file", close_conn);
    }

    if (fd != -1) {
      char buffer[4096] = {0};
      ssize_t bytes_read = read(fd, buffer, sizeof(buffer) - 1);

      if (bytes_read == -1) {
        perror("ERR: read");
        message("500", "Internal Server Error", "read error", 1);
      } else {
        message("200", "OK", buffer, close_conn);
      }

      close(fd);
    }

  } else if (strcmp(method->value, "POST") == 0) {
    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd == -1) {
      perror("ERR: couldn't open file");
      message("500", "Internal Server Error", "couldn't open file", 1);
    }

    if (fd != -1) {
      write(fd, body->value, strlen(body->value));
      close(fd);
      message("201", "Created", NULL, close_conn);
    }
  }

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
