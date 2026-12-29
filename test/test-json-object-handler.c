#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/json-object-handler.h"

static void check_raw(const char *input, const char *key,
                      const char *expected) {
  char *actual = json_get_raw(input, key);

  if ((actual == NULL && expected == NULL) ||
      (actual != NULL && expected != NULL && strcmp(actual, expected) == 0)) {
    free(actual);
    return;
  }

  fprintf(stderr, "json_get_raw failed: %s\n", key);
  fprintf(stderr, "expected: %s\n", expected ? expected : "(NULL)");
  fprintf(stderr, "actual:   %s\n", actual ? actual : "(NULL)");

  free(actual);
  exit(EXIT_FAILURE);
}

int main(void) {
  const char *input = "{"
                      "\"version\":\"2026120701\","
                      "\"count\":5,"
                      "\"number\":1.50,"
                      "\"enabled\":true,"
                      "\"disabled\":false,"
                      "\"options\":[\"yes\",\"no\"],"
                      "\"data\":{\"x\":{\"y\":1}},"
                      "\"empty\":null,"
                      "\"formatted\":[\n  1,\n  2\n]"
                      "}";

  check_raw(input, "version", "\"2026120701\"");
  check_raw(input, "count", "5");
  check_raw(input, "number", "1.50");
  check_raw(input, "enabled", "true");
  check_raw(input, "disabled", "false");
  check_raw(input, "options", "[\"yes\",\"no\"]");
  check_raw(input, "data", "{\"x\":{\"y\":1}}");
  check_raw(input, "empty", "null");
  check_raw(input, "formatted", "[\n  1,\n  2\n]");
  check_raw(input, "missing", NULL);
  check_raw("{}", "missing", NULL);

  /* Large JSON array */
  {
    size_t n = 10000;
    char *large = malloc(n + 32);
    char *expected = malloc(n + 5);

    if (large == NULL || expected == NULL) {
      free(large);
      free(expected);
      return EXIT_FAILURE;
    }

    expected[0] = '[';
    expected[1] = '"';
    memset(expected + 2, 'a', n);
    expected[n + 2] = '"';
    expected[n + 3] = ']';
    expected[n + 4] = '\0';

    snprintf(large, n + 32, "{\"questions\":%s}", expected);

    check_raw(large, "questions", expected);

    free(large);
    free(expected);
  }

  puts("json-object-handler OK");

  return EXIT_SUCCESS;
}
