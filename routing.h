#ifndef ROUTING_H
#define ROUTING_H

void handle_route(const char *method, const char *path, const char *body, int close_conn);

#endif
