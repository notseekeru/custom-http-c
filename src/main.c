#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "hashmap.h"
#include "http_handle.h"

int main() {
  signal(SIGPIPE, SIG_IGN); // ignore SIGPIPE signal when browser closes mid socket

  int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (socket_fd < 0) {
    perror("socket");
    exit(1);
  }

  int opt = 1; // reuses address or whatever i just picked up this code
  if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
    perror("setsockopt");
  }

  struct sockaddr_in addr = {0};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(8900); // port number of the program
  addr.sin_addr.s_addr = INADDR_ANY;

  if (bind(socket_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    perror("bind");
    exit(1);
  }

  if (listen(socket_fd, 1) < 0) {
    perror("listen");
    exit(1);
  }

  while (1) {
    int client_fd = accept(socket_fd, 0, 0);
    if (client_fd < 0) {
      perror("accept");
      continue;
    }
    char msg_buffer[4096] = {0};
    if (read(client_fd, msg_buffer, sizeof(msg_buffer) - 1) > 0) {
      handle_request(client_fd, msg_buffer);
    }

    close(client_fd);
  }

  // TODO: add proper graceful shutdown and cleanup code here, i feel like a larper when looking at the code having to copy paste online and not understanding it, so revisit it later when you do
  shutdown(socket_fd, 1);
  close(socket_fd);
}
