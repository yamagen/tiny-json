# tiny-json

A lightweight JSON parser and object handler written in C.

tiny-json is designed for small, independent applications that require JSON processing without external JSON libraries.

## Features

- Written in C
- No external JSON library dependencies
- Recursive JSON parsing
- JSON object member extraction
- Unicode escape decoding
- Fatal and non-fatal error handling modes
- JSON syntax validation
- Nesting depth protection
- Buffer size overflow protection
- Regression tests with AddressSanitizer

## Components

| File                    | Description                    |
| ----------------------- | ------------------------------ |
| `tiny-json.c`           | Core JSON parser               |
| `tiny-json.h`           | Parser API                     |
| `json-object-handler.c` | JSON object handling utilities |
| `json-object-handler.h` | Object handler API             |

## Usage

Include the source and header files in your project.

The traditional initialization function preserves fatal error handling:

```c
tjson_t json;
tjson_init(&json, "input", text);
```

For non-fatal error handling:

```c
tjson_t json;
tjson_init_safe(&json, "input", text);

if (!tjson_validate(&json)) {
  fprintf(stderr, "%s\n", tjson_error(&json));
}
```

## Testing

```sh
make test
```

To remove generated binaries:

```sh
make clean
```

## Design Policy

- Keep the implementation small and independent.
- Preserve existing source-level APIs where possible.
- Treat unescaped string content as byte sequences.
- Decode Unicode escapes into UTF-8.
- Avoid unnecessary dependencies.
- Centralize memory management and error handling.

## Implementation Limits

- Embedded NUL characters are not supported.
- Raw UTF-8 byte sequences are not validated.
- Numeric conversion uses `strtod()` and is subject to locale and floating-point range limitations.
- JSON nesting through the value parser is limited to 128 levels.
- Non-fatal error handling in the object handler is under development.

## Version

See `VERSION`.

## Development Notes

See [docs/memo.md](docs/memo.md).

## License

See `LICENSE`.
