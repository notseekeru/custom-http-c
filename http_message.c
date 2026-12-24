#include "http_message.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

void message(char *code, char *phrase, char *mime, char *body, int is_close_conn) {
  char date[64];
  time_t t = time(NULL);

  strftime(date, sizeof(date), "%a, %d %b %Y %H:%M:%S GMT", gmtime(&t));

  printf(
      "HTTP/1.1 %s %s\r\n"
      "Date: %s\r\n"
      "Server: C TCP/HTTP-1.1 Engine\r\n"
      "%s"
      "Content-Length: %zu\r\n"
      "Content-Type: %s\r\n"
      "Connection: %s\r\n"
      "\r\n"
      "%s%s",
      code,
      phrase,
      date,
      strcmp(code, "405") == 0 ? "Allow: GET, POST\r\n" : "",
      body ? strlen(body) + 1 : (size_t)0,
      mime ? mime : "text/plain",
      is_close_conn ? "close" : "keep-alive",
      body ? body : "",
      body ? "\n" : "");
}
