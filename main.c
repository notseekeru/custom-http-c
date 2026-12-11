#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kv_helper.c"
#include "split.c"

int main() {
    char request[] = // rfc compliant request
        "POST /api/v1/users?name=alice HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "User-Agent: CustomClient/1.0\r\n"
        "Accept: application/json\r\n"
        "Content-Type: application/json; charset=utf-8\r\n"
        "Content-Length: 46\r\n"
        "Connection: close\r\n"
        "\r\n"
        "{\"username\":\"jdoe\",\"email\":\"jdoe@example.com\"}";

    printf("\r\n");

    char *request_parts[64] = {0};
    split(request, '\n', request_parts);

    char *head[64] = {0};
    char *body[64] = {0};

    for (size_t i = 0; i < 64 && request_parts[i] != NULL; i++) {
        if (strcmp(request_parts[i], "\r")) {
            head[i] = request_parts[i];
        } else {
            i += 1;
            if (request_parts[i] != NULL) {
                body[0] = request_parts[i];
            }

            break;
        }
    }

    char *request_line[64] = {0};
    request_line[0] = head[0];

    char *line_parts[64] = {0};
    split(*request_line, ' ', line_parts);

    KVPair *headers[64] = {0};

    for (size_t i = 1; i < 64 && head[i] != NULL; i++) { // start from 1 to skip the request line
        head[i][strcspn(head[i], "\r")] = '\0';

        char *header_parts[64] = {0};
        char *value = strchr(head[i], ':');

        if (value != NULL) {
            *value = '\0'; // overwrite the colon with a null terminator
            header_parts[0] = head[i];
            header_parts[1] = value + 1; // move past the colon address byte to get the value part of the header
            header_parts[1] += strspn(header_parts[1], " ");
            headers[i - 1] = kv_helper(header_parts[0], header_parts[1]);
        }
    }

    line_parts[2][strcspn(line_parts[2], "\r")] = '\0'; // truncated the n'th character and the rest of the string after it

    KVPair *method = kv_helper("method", line_parts[0]);
    if (method == NULL)
        return 1;

    KVPair *request_target = kv_helper("request_target", line_parts[1]);
    if (request_target == NULL)
        return 1;

    KVPair *protocol = kv_helper("protocol", line_parts[2]);
    if (protocol == NULL)
        return 1;

    if ((strcmp(method->value, "GET") != 0) && (strcmp(method->value, "POST") != 0)) {
        printf("ERR: Method is unknown: %s\n", method->value);
    }

    if (strcmp(protocol->value, "HTTP/1.1") != 0) {
        printf("ERR: Protocol is unknown: %s. only HTTP/1.1 is supported\n", protocol->value);
    }

    KVPair *parsed_params[64] = {0};
    KVPair *path = NULL;
    KVPair *raw_query = NULL;

    if (strstr(request_target->value, "?") != NULL) {
        char *target_parts[64] = {0};
        char *raw_params[64] = {0};

        char target_copy[256];
        strcpy(target_copy, request_target->value);

        split(target_copy, '?', target_parts);

        path = kv_helper("path", target_parts[0]);
        if (path == NULL)
            return 1;

        raw_query = kv_helper("raw_query", target_parts[1]);

        if (raw_query->value != NULL && *raw_query->value != '\0') {

            split(target_parts[1], '&', raw_params);

            if (strstr(raw_params[0], "=") != NULL) {
                for (int i = 0; i < 64 && raw_params[i] != NULL; i++) {
                    char *param_parts[64] = {0};
                    split(raw_params[i], '=', param_parts);

                    parsed_params[i] = kv_helper(param_parts[0], param_parts[1]);
                }
            }
        }
    } else {
        path = kv_helper("path", line_parts[1]);
        if (path == NULL)
            return 1;
    }

    if (strcmp(path->value, "/index.html") != 0) {
        printf("WARN: path is unknown: %s\n", path->value);
    }

    printf("\n--- REQUEST LINE & TARGET ---\n");
    KVPair *fields[] = {method, request_target, protocol, path, raw_query};
    for (size_t i = 0; i < 5; i++) {
        if (fields[i] != NULL) {
            printf("%s: %s\n", fields[i]->key, fields[i]->value);
        }
    }

    printf("\n--- QUERY PARAMS ---\n");
    for (size_t i = 0; i < 64 && parsed_params[i] != NULL; i++) {
        printf("  %s: %s\n", parsed_params[i]->key, parsed_params[i]->value);
    }

    printf("\n--- HEADERS ---\n");
    for (size_t i = 0; i < 64 && headers[i] != NULL; i++) {
        printf("  %s: %s\n", headers[i]->key, headers[i]->value);
    }

    printf("\n--- BODY ---\n");
    printf("%s\n", body[0] != NULL ? body[0] : "(empty)");

    free_kv_pair(method);
    free_kv_pair(request_target);
    free_kv_pair(protocol);
    free_kv_pair(path);
    free_kv_pair(raw_query);
    for (int i = 0; i < 64; i++) {
        if (parsed_params[i] != NULL) {
            free(parsed_params[i]->key);
            free(parsed_params[i]->value);
            free(parsed_params[i]);
        }
        if (headers[i] != NULL) {
            free(headers[i]->key);
            free(headers[i]->value);
            free(headers[i]);
        }
    }

    return 0;
}
