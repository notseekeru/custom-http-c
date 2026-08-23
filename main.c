#include <stdio.h>

const char* extract_path_pointer(const char *request_line) {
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
  const char* request = "Red Green Blue";
  extract_path_pointer(request);
  return 0;
}
