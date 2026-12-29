#include "http_message.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

void message(int fd, HttpResponse res) {
  char date[64];
  time_t t = time(NULL);

  strftime(date, sizeof(date), "%a, %d %b %Y %H:%M:%S GMT", gmtime(&t));

  dprintf(
      fd,
      "HTTP/1.1 %s %s\r\n"
      "Date: %s\r\n"
      "Server: C TCP/HTTP-1.1 Engine\r\n"
      "%s"
      "Content-Length: %zu\r\n"
      "Content-Type: %s\r\n"
      "Connection: %s\r\n"
      "\r\n"
      "%s%s",
      res.code,
      res.phrase,
      date,
      (strcmp(res.code, "405") == 0 || strcmp(res.code, "204") == 0) ? "Allow: GET, POST, HEAD, OPTIONS\r\n" : "",
      res.body ? strlen(res.body) + 1 : (size_t)0,
      res.mime ? res.mime : "text/plain",
      res.close_conn ? "close" : "keep-alive",
      (res.body && !res.head_only) ? res.body : "",
      (res.body && !res.head_only) ? "\n" : "");
}
