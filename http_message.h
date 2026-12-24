#ifndef HTTP_MESSAGE_H
#define HTTP_MESSAGE_H

typedef struct {
  const char *code;
  const char *phrase;
  const char *mime;
  const char *body;
  int close_conn;
  int head_only;
} HttpResponse;

void message(HttpResponse res);

#define send_msg(...) message((HttpResponse){ __VA_ARGS__ })

#endif
