#include <stdio.h>

const char* extract_path(const char *request_line) {
  while (*request_line != '\0') {
    if (*request_line == ' ') {
        printf("\n");
    } else {
        printf("%c", *request_line);
    }
    request_line++;
  }

  printf("\n");

  return NULL;
}

int main() {
  const char* request = "GET / HTTP/1.1\r\n";
  extract_path(request);
  return 0;
}
