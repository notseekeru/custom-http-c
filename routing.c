#include "routing.h"
#include "http_message.h"
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

void handle_route(const char *method, const char *path, const char *body, int close_conn) {
  char filename[1024];
  snprintf(filename, sizeof(filename), "app/%s", path);

  if (strcmp(method, "GET") == 0) {
    int fd = open(filename, O_RDONLY, 0644);

    if (fd == -1) {
      perror("ERR: couldn't open file");
      message("404", "Not Found", "couldn't open file", close_conn);
      return;
    }

    char buffer[4096] = {0};
    ssize_t bytes_read = read(fd, buffer, sizeof(buffer) - 1);

    if (bytes_read == -1) {
      perror("ERR: read");
      message("500", "Internal Server Error", "read error", 1);
    } else {
      message("200", "OK", buffer, close_conn);
    }

    close(fd);
  } else if (strcmp(method, "POST") == 0) {
    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd == -1) {
      perror("ERR: couldn't open file");
      message("500", "Internal Server Error", "couldn't open file", 1);
      return;
    }

    if (body != NULL) {
      write(fd, body, strlen(body));
    }
    close(fd);
    message("201", "Created", NULL, close_conn);
  }
}
