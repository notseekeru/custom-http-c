#include "routing.h"
#include "http_message.h"
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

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
  if (!path) return 0;
  size_t len = strlen(path);
  if (strstr(path, "../")) return 0;
  if (!strcmp(path, "..")) return 0;
  if (len >= 3 && !strcmp(path + len - 3, "/..")) return 0;
  return 1;
}

void handle_route(const char *method, const char *path, const char *body, int is_close_conn) {

  char filename[1024];
  snprintf(filename, sizeof(filename), "app/%s", path);

  if (strcmp(method, "GET") == 0) {
    int fd = open(filename, O_RDONLY, 0644);

    if (fd == -1) {
      perror("ERR: couldn't open file");
      message("404", "Not Found", NULL, "couldn't open file", is_close_conn);
      return;
    }

    char buffer[4096] = {0};
    ssize_t bytes_read = read(fd, buffer, sizeof(buffer) - 1);

    close(fd);

    if (bytes_read == -1) {
      perror("ERR: read");
      message("500", "Internal Server Error", NULL, "read error", 1);
    } else {
      message("200", "OK", get_mime(path), buffer, is_close_conn);
    }

  } else if (strcmp(method, "POST") == 0) {
    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd == -1) {
      perror("ERR: couldn't open file");
      message("500", "Internal Server Error", NULL, "couldn't open file", 1);
      return;
    }

    if (body != NULL) {
      write(fd, body, strlen(body));
    }

    close(fd);
    message("201", "Created", NULL, NULL, is_close_conn);
  }
}
