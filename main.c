#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Goal: Extract "/index.html" from "GET /index.html HTTP/1.1"
// You cannot use strtok, strstr, or any high-level string function.
// Only pointer arithmetic and malloc.

// 1. Find the first space.
// 2. Move the pointer to the character after the first space.
// 3. Find the second space.
// 4. Allocate memory for the substring (use malloc).
// 5. Copy the substring into the allocated memory.
// 6. Return the pointer.
// Bonus: Handle edge cases (no space, invalid format).

const char* extract_path(const char *request_line) {
  for (int i = 0; request_line[i] != '\0'; i++) {
    if (request_line[i] == ' ') {
        printf("\n");
    } else {
        printf("%c", request_line[i]);
    }
  }

  return NULL;
}

int main() {

  const char *request = "Red Green Blue";

  extract_path(request);

  return 0;
}
