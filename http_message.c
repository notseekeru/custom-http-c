#include "http_message.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

void message(char *code, char *phrase, char *body) {
  char date[64];
  time_t t = time(NULL);

  strftime(date, sizeof(date), "%a, %d %b %Y %H:%M:%S GMT", gmtime(&t));

  printf(
      "HTTP/1.1 %s %s\r\n"
      "Date: %s\r\n"
      "Server: C NixOS TCP/HTTP Engine\r\n"
      "Content-Length: %zu\r\n"
      "Content-Type: text/plain\r\n"
      "Connection: keep-alive\r\n"
      "\r\n"
      "%s%s",
      code,
      phrase,
      date,
      body ? strlen(body) + 1 : (size_t)0,
      body ? body : "",
      body ? "\n" : ""
  );
}
