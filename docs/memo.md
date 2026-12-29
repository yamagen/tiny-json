# tiny-json Development Memo

## 2026-12-29 — Independent Repository

Version: 0.2.0 (development)

tiny-json was separated from the JCOS2 development tree for independent maintenance and reuse across multiple projects.

The immediate motivation was to handle malformed JSON submitted to CGI applications without terminating the process unexpectedly.

## Design Principles

- Small and self-contained implementation in C.
- Minimal external dependencies.
- Source-level backward compatibility.
- Explicit memory management.
- Centralized error handling.
- Centralized buffer capacity management.
- Separation of JSON parsing from application-specific processing.
- Long-term maintainability.

## Completed Changes

- [x] Non-fatal parser initialization
- [x] Persistent parser error state
- [x] Error message retrieval
- [x] Centralized error handling through `tjson_fail()`
- [x] Error propagation through recursive parsing
- [x] JSON validation API
- [x] Nesting depth limitation
- [x] Nesting boundary tests
- [x] Memory allocation failure propagation
- [x] Centralized buffer reservation
- [x] Buffer size overflow protection
- [x] JSON-specific whitespace recognition
- [x] JSON number syntax checking
- [x] Embedded NUL rejection
- [x] AddressSanitizer regression tests
- [x] Independent repository and Makefile

## Intentional Design Decisions

### Byte-Oriented String Handling

Unescaped string content is treated as a sequence of bytes.

Raw UTF-8 validation and Unicode normalization are outside the scope of this library.

Unicode escape sequences are decoded into UTF-8.

### Embedded NUL

Although JSON permits `\u0000`, tiny-json rejects embedded NUL characters to preserve compatibility with conventional NUL-terminated C strings.

### Error Handling

The existing `tjson_init()` retains fatal error handling.

The new `tjson_init_safe()` allows the caller to recover from parser errors.

### Distribution

The library is distributed as C source and header files.

A separately installed shared or static library is not currently required.

## Remaining Tasks

- [x] Adapt json-object-handler to non-fatal error handling
- [ ] Add allocation failure injection tests
- [ ] Review locale dependence of numeric conversion
- [ ] Review nesting limits for direct array and object parser calls
- [ ] Review and document the public API
- [ ] Prepare a stable release

## Related Projects

| Project  | Planned action            |
| -------- | ------------------------- |
| JCOS2    | Continue integration      |
| cw-tools | Adopt the revised library |
| SUI      | Adopt the revised library |
| CHI-chan | Adopt the revised library |
| AskQue   | Evaluate reuse            |

## Related Issues

- https://github.com/yamagen/cw-tools/issues/4
- https://github.com/yamagen/sui/issues/1
- https://github.com/yamagen/chi-chan/issues/1

## Scope

Application-specific modules, including answer validation and account registration, are maintained outside tiny-json.
