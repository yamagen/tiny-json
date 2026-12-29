#ifndef JSON_OBJECT_HANDLER_H
#define JSON_OBJECT_HANDLER_H

#include <stddef.h>

int json_get_string(const char *input, const char *key, char *value,
                    size_t size);

int json_get_int(const char *json, const char *key, int *value);

char *json_get_raw(const char *input, const char *key);

#endif
