#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "tiny-json.h"

static int check(const char *text, bool expected) {
  tjson_t json;
  bool valid;

  tjson_init_safe(&json, "test", text);

  valid = tjson_validate(&json);

  if (valid != expected) {
    fprintf(stderr, "FAIL: %s\n", text);
    return 1;
  }

  printf("OK: %.60s", text);

  if (strlen(text) > 60) {
    printf("...");
  }

  if (tjson_failed(&json)) {
    printf(" -- %s", tjson_error(&json));
  }

  putchar('\n');

  return 0;
}

static int check_depth(size_t depth, bool expected) {
  char *text = malloc(depth * 2 + 2);
  int result;

  if (text == NULL)
    return 1;

  for (size_t i = 0; i < depth; i++) {
    text[i] = '[';
    text[depth + 1 + i] = ']';
  }

  text[depth] = '0';
  text[depth * 2 + 1] = '\0';

  printf("Testing nesting depth %zu\n", depth);

  result = check(text, expected);

  free(text);

  return result;
}

int main(void) {
  int failed = 0;

  /* Valid JSON */
  failed += check("{}", true);
  failed += check("[]", true);
  failed += check("123", true);
  failed += check("false", true);
  failed += check("null", true);
  failed += check("\"hello\"", true);
  failed += check("\"\\u3042\"", true);
  failed += check("{\"a\":[1,2,3]}", true);

  /* Invalid JSON */
  failed += check("{", false);
  failed += check("[1,]", false);
  failed += check("{\"a\":}", false);
  failed += check("{\"a\" 1}", false);
  failed += check("\"hello", false);
  failed += check("\"\\x\"", false);
  failed += check("\"\\u12\"", false);
  failed += check("\"\\uZZZZ\"", false);
  failed += check("\"\\uD800\"", false);
  failed += check("[{\"a\":[1,]}]", false);
  failed += check("true false", false);

  /* JSON whitespace */
  failed += check(" \t\r\n{} \t\r\n", true);
  failed += check("\f{}", false);
  failed += check("\v{}", false);
  failed += check("{}\f", false);
  failed += check("{}\v", false);

  /* Nesting depth */
  failed += check_depth(127, true);
  failed += check_depth(128, true);
  failed += check_depth(129, false);
  failed += check_depth(1024, false);

  /* Valid numbers */
  failed += check("0", true);
  failed += check("-0", true);
  failed += check("-123", true);
  failed += check("0.25", true);
  failed += check("1.2e-3", true);
  failed += check("1E+10", true);

  /* Invalid numbers */
  failed += check("0123", false);
  failed += check("-01", false);
  failed += check("+123", false);
  failed += check(".25", false);
  failed += check("1.", false);
  failed += check("1e", false);
  failed += check("1e+", false);
  failed += check("0xFF", false);
  failed += check("NaN", false);
  failed += check("Infinity", false);

  /* Embedded NUL */
  failed += check("\"\\u0000\"", false);
  failed += check("\"email\\u0000xyz\"", false);
  failed += check("{\"email\\u0000\":\"test\"}", false);

  /* Valid Unicode */
  failed += check("\"\\u3042\"", true);
  failed += check("\"\\uD83D\\uDE00\"", true);
  failed += check("\"\\\\u0000\"", true);


  if (failed)
    return EXIT_FAILURE;

  puts("tiny-json test OK");

  return EXIT_SUCCESS;
}
