// Drive/github/jcos2/src/json-object-handler.c
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "json-object-handler.h"
#include "tiny-json.h"

static int json_find_value(const char *input,
                           const char *key,
                           size_t *start,
                           size_t *length) {
  tjson_t json;
  bool found = false;

  if (input == NULL || key == NULL)
    return -1;

  tjson_init_safe(&json, "-", input);

  if (tjson_peek(&json) != '{')
    return -1;

  if (!tjson_validate(&json))
    return -1;

  tjson_init_safe(&json, "-", input);
  tjson_expect(&json, '{');

  while (!tjson_failed(&json)) {
    char *name;
    bool match;
    size_t pos;

    if (tjson_peek(&json) == '}')
      break;

    name = tjson_parse_string(&json);

    if (name == NULL)
      return -1;

    match = strcmp(name, key) == 0;
    free(name);

    tjson_expect(&json, ':');
    tjson_skip_ws(&json);

    pos = json.pos;

    tjson_skip_value(&json);

    if (tjson_failed(&json))
      return -1;

    if (match && !found) {
      *start = pos;
      *length = json.pos - pos;
      found = true;
      break;
    }

    if (tjson_peek(&json) == '}')
      break;

    tjson_expect(&json, ',');
  }

  return found ? 0 : -1;
}

int json_get_string(const char *input,
                    const char *key,
                    char *value,
                    size_t size) {
  tjson_t json;
  size_t start, length;
  size_t len;
  char *s;

  if (value == NULL || size == 0)
    return -1;

  if (json_find_value(input, key,
                      &start, &length) != 0)
    return -1;

  tjson_init_safe(&json, "-", input);
  json.pos = start;

  s = tjson_parse_string(&json);

  if (s == NULL)
    return -1;

  len = strlen(s);

  if (len >= size) {
    free(s);
    return -1;
  }

  memcpy(value, s, len + 1);
  free(s);

  return 0;
}

int json_get_int(const char *input,
                 const char *key,
                 int *value) {
  tjson_t json;
  size_t start, length;
  double n;

  if (value == NULL)
    return -1;

  if (json_find_value(input, key,
                      &start, &length) != 0)
    return -1;

  tjson_init_safe(&json, "-", input);
  json.pos = start;

  n = tjson_parse_number(&json);

  if (tjson_failed(&json))
    return -1;

  if (n < INT_MIN || n > INT_MAX)
    return -1;

  if (n != (double)(int)n)
    return -1;

  *value = (int)n;

  return 0;
}

char *json_get_raw(const char *input,
                   const char *key) {
  size_t start, length;
  char *value;

  if (json_find_value(input, key,
                      &start, &length) != 0)
    return NULL;

  value = malloc(length + 1);

  if (value == NULL)
    return NULL;

  memcpy(value, input + start, length);
  value[length] = '\0';

  return value;
}

#ifdef TESTJSON
/*
  Test program for json_get_string
  to compile:
  gcc -DTESTJSON -o test-json-object-handler json-object-handler.c tiny-json.c
 */
#include <stdio.h>

int main(void) {
  const char *json = "{\"email\":\"yamagen@m.isct.ac.jp\",\"protocol\":1}";
  char email[256];
  int protocol;

  if (json_get_string(json, "email", email, sizeof email) != 0) {
    fprintf(stderr, "json_get_string failed\n");
    return EXIT_FAILURE;
  }

  if (json_get_int(json, "protocol", &protocol) != 0) {
    fprintf(stderr, "json_get_int failed\n");
    return EXIT_FAILURE;
  }

  printf("email: %s\n", email);
  printf("protocol: %d\n", protocol);

  return EXIT_SUCCESS;
}

#endif
