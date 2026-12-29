#include "routing.h"
#include "http_message.h"
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static char *get_mime(const char *path) {
  const char *ext = strrchr(path, '.');               // str"r"chr reads from the right of the extension
  if (ext == NULL) return "application/octet-stream"; // return ext == NULL here so *ext doesnt crash the program since it will null on ext from others in sequence
  if (strcmp(ext, ".html") == 0) return "text/html";
  if (strcmp(ext, ".css") == 0) return "text/css";
  if (strcmp(ext, ".js") == 0) return "application/javascript";
  if (strcmp(ext, ".json") == 0) return "application/json";
  return "application/octet-stream";
}

int is_safe_path(const char *path) {            // dead simple path traversal since we prepend
  if (path == NULL || path[0] != '/') return 0; // Must start with '/'
  if (strstr(path, "..") != NULL) return 0;     // Block any ".." traversal
  if (strchr(path, '\\') != NULL) return 0;     // Block backslashes
  return 1;
}

void handle_route(int client_fd, const char *method, const char *path, const char *body, int is_close_conn) {

  if (is_safe_path(path) == 0) {
    send_msg(client_fd, .code = "403", .phrase = "Forbidden", .body = "Forbidden", .close_conn = 1);
    return;
  }

  char filename[1024];
  if (strcmp(path, "/") == 0) {
    snprintf(filename, sizeof(filename), "app/index.html");
  } else {
    snprintf(filename, sizeof(filename), "app/%s", path);
  }

  if (strcmp(method, "GET") == 0) {

    int fd = open(filename, O_RDONLY | O_NOFOLLOW);
    if (fd == -1) {
      fprintf(stderr, "ERR: couldn't open '%s': %s\n", filename, strerror(errno));
      send_msg(client_fd, .code = "404", .phrase = "Not Found", .body = "couldn't open file", .close_conn = is_close_conn);
      return;
    }

    char buffer[4096] = {0};
    ssize_t bytes_read = read(fd, buffer, sizeof(buffer) - 1);

    close(fd);

    if (bytes_read == -1) {
      fprintf(stderr, "ERR: read '%s': %s\n", filename, strerror(errno));
      send_msg(client_fd, .code = "500", .phrase = "Internal Server Error", .body = "read error", .close_conn = 1);
    } else {
      send_msg(client_fd, .code = "200", .phrase = "OK", .mime = get_mime(filename), .body = buffer, .close_conn = is_close_conn);
    }
  } else if (strcmp(method, "POST") == 0) {

    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0644);
    if (fd == -1) {
      fprintf(stderr, "ERR: couldn't open '%s': %s\n", filename, strerror(errno));
      send_msg(client_fd, .code = "500", .phrase = "Internal Server Error", .body = "couldn't open file", .close_conn = 1);
      return;
    }

    if (body != NULL) {
      write(fd, body, strlen(body));
    }

    close(fd);
    send_msg(client_fd, .code = "201", .phrase = "Created", .close_conn = is_close_conn);
  } else if (strcmp(method, "HEAD") == 0) {

    int fd = open(filename, O_RDONLY | O_NOFOLLOW);
    if (fd == -1) {
      fprintf(stderr, "ERR: couldn't open '%s': %s\n", filename, strerror(errno));
      send_msg(client_fd, .code = "404", .phrase = "Not Found", .body = "couldn't open file", .close_conn = is_close_conn);
      return;
    }

    char buffer[4096] = {0};
    ssize_t bytes_read = read(fd, buffer, sizeof(buffer) - 1);

    close(fd);

    if (bytes_read == -1) {
      fprintf(stderr, "ERR: read '%s': %s\n", filename, strerror(errno));
      send_msg(client_fd, .code = "500", .phrase = "Internal Server Error", .body = "read error", .close_conn = 1);
    } else {
      send_msg(client_fd, .code = "200", .phrase = "OK", .mime = get_mime(filename), .body = buffer, .close_conn = is_close_conn, .head_only = 1);
    }
  } else if (strcmp(method, "OPTIONS") == 0) {
    send_msg(client_fd, .code = "204", .phrase = "No Content", .close_conn = is_close_conn);
  }
}
