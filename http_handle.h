#ifndef HTTP_HANDLE_H
#define HTTP_HANDLE_H

#include "hashmap.h"

typedef struct {
    // request line
    HashMapPair *method;
    HashMapPair *request_target;
    HashMapPair *protocol;
    HashMapPair *body;

    // headers
    HashMapPair *headers[64];
} HttpRequest;

int handle_request(char *request);

#endif
