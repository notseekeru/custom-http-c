#include "http_handle.h"

int main() {
  char request[] = // rfc compliant request
      "HEAD / HTTP/1.1\r\n"
      "Host: localhost:8080\r\n"
      "User-Agent: CustomClient/1.0\r\n"
      "Accept: application/json\r\n"
      "Content-Type: application/json; charset=utf-8\r\n"
      "Content-Length: 49\r\n"
      "Connection: close\r\n"
      "\r\n"
      "{\"username\":\"jdoe\",\"email\":\"johndoe@example.com\"}";

  return handle_request(request);
}
