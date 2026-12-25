#include "routing.h"
#include "http_message.h"
#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>

static char *get_mime(const char *path) {
  const char *ext = strrchr(path, '.');        // str"r"chr reads from the right of the extension
  if (!ext) return "application/octet-stream"; // return !ext here so *ext doesnt crash the program since it will null on ext from others in sequence
  if (!strcmp(ext, ".html")) return "text/html";
  if (!strcmp(ext, ".css")) return "text/css";
  if (!strcmp(ext, ".js")) return "application/javascript";
  if (!strcmp(ext, ".json")) return "application/json";
  return "application/octet-stream";
}

int is_safe_path(const char *path) {
  if (path == NULL) return 0;

  if (path[0] == '/') {
    path = path + 1;
  }
  if (*path == '\0') {
    path = ".";
  }

  char cwd_buf[4096];
  char resolved_buf[4096];

  char *cwd = realpath("./app", cwd_buf);
  char *resolved = realpath(path, resolved_buf);

  if (cwd == NULL || resolved == NULL) return 0;

  size_t cwd_len = strlen(cwd);
  if (strncmp(resolved, cwd, cwd_len) == 0 &&
      (resolved[cwd_len] == '/' || resolved[cwd_len] == '\0')) {
    return 1;
  }

  return 0;
}

void handle_route(const char *method, const char *path, const char *body, int is_close_conn) {

  char filename[1024];
  snprintf(filename, sizeof(filename), "app/%s", path);

  if (!is_safe_path(filename)) {
    send_msg(.code = "403", .phrase = "Forbidden", .body = "Forbidden", .close_conn = 1);
    return;
  }

  if (strcmp(method, "GET") == 0) {
    int fd = open(filename, O_RDONLY, 0644);

    if (fd == -1) {
      perror("ERR: couldn't open file");
      send_msg(.code = "404", .phrase = "Not Found", .body = "couldn't open file", .close_conn = is_close_conn);
      return;
    }

    char buffer[4096] = {0};
    ssize_t bytes_read = read(fd, buffer, sizeof(buffer) - 1);

    close(fd);

    if (bytes_read == -1) {
      perror("ERR: read");
      send_msg(.code = "500", .phrase = "Internal Server Error", .body = "read error", .close_conn = 1);
    } else {
      send_msg(.code = "200", .phrase = "OK", .mime = get_mime(path), .body = buffer, .close_conn = is_close_conn);
    }

  } else if (strcmp(method, "POST") == 0) {
    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd == -1) {
      perror("ERR: couldn't open file");
      send_msg(.code = "500", .phrase = "Internal Server Error", .body = "couldn't open file", .close_conn = 1);
      return;
    }

    if (body != NULL) {
      write(fd, body, strlen(body));
    }

    close(fd);
    send_msg(.code = "201", .phrase = "Created", .close_conn = is_close_conn);
  } else if (strcmp(method, "HEAD") == 0) {
    int fd = open(filename, O_RDONLY, 0644);

    if (fd == -1) {
      perror("ERR: couldn't open file");
      send_msg(.code = "404", .phrase = "Not Found", .body = "couldn't open file", .close_conn = is_close_conn);
      return;
    }

    char buffer[4096] = {0};
    ssize_t bytes_read = read(fd, buffer, sizeof(buffer) - 1);

    close(fd);

    if (bytes_read == -1) {
      perror("ERR: read");
      send_msg(.code = "500", .phrase = "Internal Server Error", .body = "read error", .close_conn = 1);
    } else {
      send_msg(.code = "200", .phrase = "OK", .mime = get_mime(path), .body = buffer, .close_conn = is_close_conn, .head_only = 1);
    }

  } else if (strcmp(method, "OPTIONS") == 0) {
    send_msg(.code = "204", .phrase = "No Content", .close_conn = is_close_conn);
  }
}
