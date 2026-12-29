#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "tiny-json.h"

#define TJSON_MAX_DEPTH 128

static void tjson_fail(tjson_t *json, const char *message);
static void tjson_die(const tjson_t *json, const char *message);
static void *tjson_realloc(tjson_t *json, void *ptr, size_t size);
static int hex_value(char c);
static bool append_utf8(tjson_t *json,
                        char **buffer,
                        size_t *length,
                        size_t *capacity,
                        unsigned codepoint);

static unsigned tjson_parse_hex4(tjson_t *json);

static void tjson_die(const tjson_t *json, const char *message) {
  fprintf(stderr, "tiny-json: %s:%zu: %s\n", json->path ? json->path : "-",
          json->line, message);
  exit(EXIT_FAILURE);
}

static void tjson_fail(tjson_t *json, const char *message) {
  if (json->failed)
    return;

  json->failed = true;
  snprintf(json->error, sizeof(json->error), "%s", message);

  if (json->fatal)
    tjson_die(json, message);
}


static void *tjson_realloc(tjson_t *json,
                           void *ptr, size_t size) {
  void *p = realloc(ptr, size);

  if (p == NULL) {
    tjson_fail(json, "realloc failed");
    return NULL;
  }

  return p;
}

static bool tjson_reserve(tjson_t *json,
                          char **buffer,
                          size_t *capacity,
                          size_t length,
                          size_t additional) {
  size_t required;
  size_t new_capacity;
  char *p;

  if (json->failed)
    return false;

  if (additional > SIZE_MAX - length) {
    tjson_fail(json, "buffer size overflow");
    return false;
  }

  required = length + additional;

  if (required <= *capacity)
    return true;

  new_capacity = *capacity == 0 ? 32 : *capacity;

  while (new_capacity < required) {
    if (new_capacity > SIZE_MAX / 2) {
      new_capacity = required;
      break;
    }

    new_capacity *= 2;
  }

  p = tjson_realloc(json, *buffer, new_capacity);

  if (p == NULL)
    return false;

  *buffer = p;
  *capacity = new_capacity;

  return true;
}


void tjson_init(tjson_t *json, const char *path, const char *text) {
  json->path = path;
  json->text = text;
  json->length = strlen(text);
  json->pos = 0;
  json->line = 1;
  json->fatal = true;
  json->failed = false;
  json->error[0] = '\0';
  json->depth = 0;
}

void tjson_init_safe(tjson_t *json,
                     const char *path,
                     const char *text) {
  tjson_init(json, path, text);
  json->fatal = false;
}

bool tjson_failed(const tjson_t *json) {
  return json->failed;
}

const char *tjson_error(const tjson_t *json) {
  return json->failed ? json->error : NULL;
}


void tjson_skip_ws(tjson_t *json) {
  if (json->failed)
    return;

  while (json->pos < json->length) {
    unsigned char c = (unsigned char)json->text[json->pos];

    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      break;

    if (c == '\n')
      json->line++;

    json->pos++;
  }
}

char tjson_peek(tjson_t *json) {
  if (json->failed)
    return '\0';

  tjson_skip_ws(json);

  if (json->pos >= json->length)
    return '\0';

  return json->text[json->pos];
}

void tjson_expect(tjson_t *json, char expected) {
  char message[96];

  if (json->failed)
    return;

  tjson_skip_ws(json);

  if (json->pos >= json->length ||
      json->text[json->pos] != expected) {
    snprintf(message, sizeof(message),
             "expected '%c'", expected);
    tjson_fail(json, message);
    return;
  }

  json->pos++;
}

static int hex_value(char c) {
  if ('0' <= c && c <= '9')
    return c - '0';

  if ('a' <= c && c <= 'f')
    return c - 'a' + 10;

  if ('A' <= c && c <= 'F')
    return c - 'A' + 10;

  return -1;
}

static bool append_utf8(tjson_t *json,
                        char **buffer,
                        size_t *length,
                        size_t *capacity,
                        unsigned codepoint) {
  unsigned char bytes[4];
  size_t count;
  size_t i;

  if (codepoint <= 0x7f) {
    bytes[0] = (unsigned char)codepoint;
    count = 1;
  } else if (codepoint <= 0x7ff) {
    bytes[0] = (unsigned char)(0xc0 | (codepoint >> 6));
    bytes[1] = (unsigned char)(0x80 | (codepoint & 0x3f));
    count = 2;
  } else if (codepoint <= 0xffff) {
    bytes[0] = (unsigned char)(0xe0 | (codepoint >> 12));
    bytes[1] = (unsigned char)(0x80 | ((codepoint >> 6) & 0x3f));
    bytes[2] = (unsigned char)(0x80 | (codepoint & 0x3f));
    count = 3;
  } else {
    bytes[0] = (unsigned char)(0xf0 | (codepoint >> 18));
    bytes[1] = (unsigned char)(0x80 | ((codepoint >> 12) & 0x3f));
    bytes[2] = (unsigned char)(0x80 | ((codepoint >> 6) & 0x3f));
    bytes[3] = (unsigned char)(0x80 | (codepoint & 0x3f));
    count = 4;
  }

  if (!tjson_reserve(json, buffer, capacity, *length, count + 1))
    return false;

  for (i = 0; i < count; i++)
    (*buffer)[(*length)++] = (char)bytes[i];

  return true;
}

static unsigned tjson_parse_hex4(tjson_t *json) {
  unsigned value = 0;
  int i;
  int digit;

  if (json->failed)
    return 0;

  for (i = 0; i < 4; i++) {
    if (json->pos >= json->length) {
      tjson_fail(json, "incomplete Unicode escape");
      return 0;
    }

    digit = hex_value(json->text[json->pos]);

    if (digit < 0) {
      tjson_fail(json, "invalid Unicode escape");
      return 0;
    }

    json->pos++;
    value = (value << 4) | (unsigned)digit;
  }

  return value;
}

char *tjson_parse_string(tjson_t *json) {
  char *result = NULL;
  size_t length = 0;
  size_t capacity = 0;
  const char *error = NULL;

  if (json->failed)
    return NULL;

  tjson_skip_ws(json);

  if (json->pos >= json->length ||
      json->text[json->pos] != '"') {
    error = "expected string";
    goto cleanup;
  }

  json->pos++;

  while (json->pos < json->length) {
    unsigned char c =
        (unsigned char)json->text[json->pos++];

    if (c == '"') {
      if (!tjson_reserve(json, &result, &capacity, length, 1))
        goto cleanup;

      result[length] = '\0';
      return result;
    }

    if (c < 0x20) {
      error = "control character in string";
      goto cleanup;
    }

    if (c == '\\') {
      char escape;

      if (json->pos >= json->length) {
        error = "incomplete escape sequence";
        goto cleanup;
      }

      escape = json->text[json->pos++];

      switch (escape) {
      case '"':
        c = '"';
        break;

      case '\\':
        c = '\\';
        break;

      case '/':
        c = '/';
        break;

      case 'b':
        c = '\b';
        break;

      case 'f':
        c = '\f';
        break;

      case 'n':
        c = '\n';
        break;

      case 'r':
        c = '\r';
        break;

      case 't':
        c = '\t';
        break;

      case 'u': {
        unsigned codepoint = tjson_parse_hex4(json);

        if (json->failed)
          goto cleanup;

        if (codepoint == 0) {
          error = "embedded NUL is not supported";
          goto cleanup;
        }

        if (0xd800 <= codepoint &&
            codepoint <= 0xdbff) {
          unsigned low;

          if (json->pos + 2 > json->length ||
              json->text[json->pos] != '\\' ||
              json->text[json->pos + 1] != 'u') {
            error = "missing low surrogate";
            goto cleanup;
          }

          json->pos += 2;
          low = tjson_parse_hex4(json);

          if (json->failed)
            goto cleanup;

          if (low < 0xdc00 || low > 0xdfff) {
            error = "invalid low surrogate";
            goto cleanup;
          }

          codepoint = 0x10000 +
                      ((codepoint - 0xd800) << 10) +
                      (low - 0xdc00);

        } else if (0xdc00 <= codepoint &&
                   codepoint <= 0xdfff) {
          error = "unexpected low surrogate";
          goto cleanup;
        }

        if (!append_utf8(json, &result, &length, &capacity, codepoint))
          goto cleanup;

        continue;
      }

      default:
        error = "invalid escape sequence";
        goto cleanup;
      }
    }

    if (!tjson_reserve(json, &result, &capacity, length, 2))
      goto cleanup;

    result[length++] = (char)c;
  }

  error = "unterminated string";

cleanup:
  free(result);

  if (error != NULL)
    tjson_fail(json, error);

  return NULL;
}

bool tjson_consume_literal(tjson_t *json, const char *literal) {
  size_t length;

  if (json->failed)
    return false;

  tjson_skip_ws(json);

  length = strlen(literal);

  if (json->length - json->pos < length ||
      strncmp(json->text + json->pos, literal, length) != 0)
    return false;

  json->pos += length;

  return true;
}

static bool tjson_is_digit(char c) {
  return c >= '0' && c <= '9';
}

double tjson_parse_number(tjson_t *json) {
  const char *start;
  const char *p;
  char *end = NULL;
  double value;

  if (json->failed)
    return 0.0;

  tjson_skip_ws(json);

  start = json->text + json->pos;
  p = start;

  /* Sign */
  if (*p == '-')
    p++;

  /* Integer */
  if (*p == '0') {
    p++;

    if (tjson_is_digit(*p))
      goto invalid;

  } else if (*p >= '1' && *p <= '9') {
    do {
      p++;
    } while (tjson_is_digit(*p));

  } else {
    goto invalid;
  }

  /* Fraction */
  if (*p == '.') {
    p++;

    if (!tjson_is_digit(*p))
      goto invalid;

    do {
      p++;
    } while (tjson_is_digit(*p));
  }

  /* Exponent */
  if (*p == 'e' || *p == 'E') {
    p++;

    if (*p == '+' || *p == '-')
      p++;

    if (!tjson_is_digit(*p))
      goto invalid;

    do {
      p++;
    } while (tjson_is_digit(*p));
  }

  /* Conversion */
  errno = 0;
  value = strtod(start, &end);

  if (errno != 0 || end != p || !isfinite(value)) {
    tjson_fail(json, "number conversion failed");
    return 0.0;
  }

  json->pos += (size_t)(p - start);

  return value;

invalid:
  tjson_fail(json, "invalid JSON number");
  return 0.0;
}

bool tjson_parse_bool(tjson_t *json) {
  if (json->failed)
    return false;

  if (tjson_consume_literal(json, "true"))
    return true;

  if (tjson_consume_literal(json, "false"))
    return false;

  tjson_fail(json, "expected true or false");

  return false;
}

void tjson_skip_array(tjson_t *json) {
  tjson_expect(json, '[');

  if (json->failed)
    return;

  if (tjson_peek(json) == ']') {
    json->pos++;
    return;
  }

  while (!json->failed) {
    tjson_skip_value(json);

    if (json->failed)
      return;

    if (tjson_peek(json) == ']') {
      json->pos++;
      return;
    }

    tjson_expect(json, ',');
  }
}

void tjson_skip_object(tjson_t *json) {
  tjson_expect(json, '{');

  if (json->failed)
    return;

  if (tjson_peek(json) == '}') {
    json->pos++;
    return;
  }

  while (!json->failed) {
    char *key = tjson_parse_string(json);

    free(key);

    if (json->failed)
      return;

    tjson_expect(json, ':');

    if (json->failed)
      return;

    tjson_skip_value(json);

    if (json->failed)
      return;

    if (tjson_peek(json) == '}') {
      json->pos++;
      return;
    }

    tjson_expect(json, ',');
  }
}

void tjson_skip_value(tjson_t *json) {
  char c;

  if (json->failed)
    return;

  c = tjson_peek(json);

  if (c == '{' || c == '[') {
    if (json->depth >= TJSON_MAX_DEPTH) {
      tjson_fail(json, "maximum nesting depth exceeded");
      return;
    }

    json->depth++;

    if (c == '{') {
      tjson_skip_object(json);
    } else {
      tjson_skip_array(json);
    }

    json->depth--;

  } else if (c == '"') {
    char *s = tjson_parse_string(json);
    free(s);
  } else if (c == '-' || tjson_is_digit(c)) {
    (void)tjson_parse_number(json);
  } else if (tjson_consume_literal(json, "true") ||
             tjson_consume_literal(json, "false") ||
             tjson_consume_literal(json, "null")) {
    return;
  } else {
    tjson_fail(json, "invalid JSON value");
  }
}

bool tjson_validate(tjson_t *json) {
  if (json->failed)
    return false;

  tjson_skip_value(json);

  if (json->failed)
    return false;

  tjson_skip_ws(json);

  if (json->pos != json->length) {
    tjson_fail(json, "unexpected trailing content");
    return false;
  }

  return true;
}


char *tjson_parse_nullable_string(tjson_t *json) {
  if (tjson_consume_literal(json, "null"))
    return NULL;

  return tjson_parse_string(json);
}

#ifdef TJTEST

int main(int argc, char **argv) {
  FILE *fp;
  char *text;
  long size;
  tjson_t json;

  if (argc != 2) {
    fprintf(stderr, "usage: tiny-json FILE\n");
    return EXIT_FAILURE;
  }

  fp = fopen(argv[1], "rb");
  if (!fp) {
    perror(argv[1]);
    return EXIT_FAILURE;
  }

  if (fseek(fp, 0, SEEK_END) != 0) {
    fclose(fp);
    return EXIT_FAILURE;
  }

  size = ftell(fp);

  if (size < 0) {
    fclose(fp);
    return EXIT_FAILURE;
  }

  rewind(fp);

  text = malloc((size_t)size + 1);

  if (!text) {
    fclose(fp);
    return EXIT_FAILURE;
  }

  if (fread(text, 1, (size_t)size, fp) != (size_t)size) {
    free(text);
    fclose(fp);
    return EXIT_FAILURE;
  }

  text[size] = '\0';
  fclose(fp);

  tjson_init(&json, argv[1], text);
  tjson_skip_value(&json);
  tjson_skip_ws(&json);

  if (json.pos != json.length) {
    fprintf(stderr, "tiny-json: %s:%zu: trailing content\n", json.path,
            json.line);
    free(text);
    return EXIT_FAILURE;
  }

  free(text);

  return EXIT_SUCCESS;
}

#endif
