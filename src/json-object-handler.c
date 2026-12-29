// Drive/github/jcos2/src/json-object-handler.c
#include <stdlib.h>
#include <string.h>

#include "json-object-handler.h"
#include "tiny-json.h"

int json_get_string(const char *input, const char *key, char *value,
                    size_t size);
int json_get_int(const char *input, const char *key, int *value);

int json_get_string(const char *input, const char *key, char *value,
                    size_t size) {

  tjson_t json;

  tjson_init(&json, "-", input);
  tjson_skip_ws(&json);
  tjson_expect(&json, '{');

  for (;;) {
    char *name;

    tjson_skip_ws(&json);

    if (tjson_peek(&json) == '}')
      break;

    name = tjson_parse_string(&json);

    tjson_skip_ws(&json);
    tjson_expect(&json, ':');
    tjson_skip_ws(&json);

    if (strcmp(name, key) == 0) {
      char *s = tjson_parse_string(&json);
      size_t len = strlen(s);

      free(name);

      if (len >= size) {
        free(s);
        return -1;
      }

      memcpy(value, s, len + 1);
      free(s);
      return 0;
    }

    free(name);
    tjson_skip_value(&json);

    tjson_skip_ws(&json);

    if (tjson_peek(&json) == ',') {
      tjson_expect(&json, ',');
      continue;
    }

    if (tjson_peek(&json) == '}')
      break;

    return -1;
  }

  return -1;
}

int json_get_int(const char *input, const char *key, int *value) {

  tjson_t json;

  tjson_init(&json, "-", input);
  tjson_skip_ws(&json);
  tjson_expect(&json, '{');

  for (;;) {
    char *name;

    tjson_skip_ws(&json);

    if (tjson_peek(&json) == '}')
      break;

    name = tjson_parse_string(&json);

    tjson_skip_ws(&json);
    tjson_expect(&json, ':');
    tjson_skip_ws(&json);

    if (strcmp(name, key) == 0) {
      double n = tjson_parse_number(&json);

      free(name);
      *value = (int)n;
      return 0;
    }

    free(name);
    tjson_skip_value(&json);

    tjson_skip_ws(&json);

    if (tjson_peek(&json) == ',') {
      tjson_expect(&json, ',');
      continue;
    }

    if (tjson_peek(&json) == '}')
      break;

    return -1;
  }

  return -1;
}

char *json_get_raw(const char *input, const char *key) {
  tjson_t json;

  tjson_init(&json, "-", input);
  tjson_skip_ws(&json);
  tjson_expect(&json, '{');

  for (;;) {
    char *name;
    size_t start;
    size_t len;
    int match;

    tjson_skip_ws(&json);

    if (tjson_peek(&json) == '}')
      break;

    name = tjson_parse_string(&json);
    match = strcmp(name, key) == 0;
    free(name);

    tjson_expect(&json, ':');
    tjson_skip_ws(&json);

    start = json.pos;
    tjson_skip_value(&json);
    len = json.pos - start;

    if (match) {
      char *value = malloc(len + 1);

      if (value == NULL)
        return NULL;

      memcpy(value, input + start, len);
      value[len] = '\0';

      return value;
    }

    tjson_skip_ws(&json);

    if (tjson_peek(&json) == ',') {
      tjson_expect(&json, ',');
      continue;
    }

    break;
  }

  return NULL;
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
