# GAUSS — Coding Style

This is the canonical coding style for the **gauss** project. Every session, every
contributor and every tool working on this codebase MUST follow it. When in doubt,
match the existing code in `src/`.

The style is deliberately strict and defensive: gauss is a cryptography and
cryptanalysis library where silent bugs (uninitialized memory, unchecked returns,
double frees) are dangerous. The rules below exist to make those bug classes hard to
write in the first place.

---

## 1. Braces

- The opening `{` goes on the **same line** as the construct that introduces it —
  functions, `if`, `else`, `for`, `while`, `do`, `switch`.

```c
int gauss_do_thing(int x) {
    if(x > 0) {
        return x;
    }

    return 0;
}
```

- **Never** omit braces, even for a single-line body.

```c
/* correct */
if(!ptr) {
    return GAUSS_ERR_NULL_ARG;
}

/* WRONG */
if(!ptr)
    return GAUSS_ERR_NULL_ARG;
```

- Do **not** introduce bare `{ ... }` blocks purely to visually separate two
  non-conditional conceptual sections. Use a single blank line for a small break and a
  double blank line (`\n\n`) for a clear conceptual boundary instead (see rule 10).

## 2. Function signatures

- Return type, function name and the opening brace all live on the **same line** as the
  signature.

```c
gauss_status_t gauss_buffer_alloc(gauss_buffer_t *buf, size_t cap) {
```

- Keep all parameters on the same line. Only when the parameter list is genuinely too
  long to read does it wrap, one parameter per line, aligned under the first.

## 3. Spacing

- **No** space between a keyword and its `(`: write `if(`, `for(`, `while(`,
  `switch(` — not `if (`.
- A normal space before the opening `{`.
- In `for` loops, put spaces **around** the semicolons:

```c
for(i = 0 ; i < len ; i++) {
```

- Indentation is **4 spaces**. No tabs.

## 4. Variable declarations

- Declare **all** local variables at the **top of the function**, and **always
  initialize** them — even when the initializer looks redundant. This prevents
  uninitialized-access bugs by construction.
- Choose a deliberate "invalid" sentinel as the initial value where one exists for the
  type:
  - pointers: `NULL`
  - file descriptors / indices that can be invalid: `-1`
  - sizes / counts: `0`
  - status codes: the error default (e.g. `GAUSS_ERR`), upgraded to `GAUSS_OK` only on
    the success path.

```c
gauss_status_t gauss_example(const uint8_t *in, size_t len) {
    gauss_status_t status = GAUSS_ERR;
    uint8_t *tmp = NULL;
    int fd = -1;
    size_t i = 0;
    ...
}
```

- **Loop counters are declared at the top too**, then reused in the loop header
  (`for(i = 0 ; ...)`), so that rule 4 holds uniformly. (If a future decision allows
  inline `for(size_t i = 0 ; ...)` counters, it must be recorded here first. Until then:
  top-declared.)

## 5. Argument validation

- The **first thing** every function does is validate its arguments, as a convention —
  before touching anything else. Null pointers, negative fds, zero lengths where zero is
  invalid, out-of-range enums, etc.

```c
if(!buf) {
    gauss_log_error("invalid buffer pointer");
    return GAUSS_ERR_NULL_ARG;
}

if(fd < 0) {
    gauss_log_error("invalid file descriptor");
    return GAUSS_ERR_BAD_ARG;
}
```

## 6. Return values

- **Check the return value of every call** whose result is needed for correctness —
  allocation, I/O, and every `gauss_*` function that returns a status. Never assume
  success.

```c
status = gauss_buffer_alloc(&buf, 64);
if(status != GAUSS_OK) {
    gauss_log_error("failed to allocate working buffer");
    return status;
}
```

## 7. void functions

- A function returning `void` ends with an explicit `return;`, by convention, even
  though it is not required by the language.

## 8. Allocating, freeing and closing

- **Allocate zeroed.** Always use `calloc` instead of `malloc`, so heap memory is
  zero-initialized — the same anti-uninitialized-read discipline as rule 4, extended to
  the heap. Prefer `calloc(count, size)` (it also checks `count * size` for overflow).

```c
/* correct */
buf = calloc(n, sizeof(*buf));

/* WRONG */
buf = malloc(n * sizeof(*buf));
```

- When growing with `realloc` (where `calloc` does not apply), zero any newly added
  region before it is read, so the "always initialized" guarantee still holds.

- **Free** pattern: check non-null, free, then null the pointer.

```c
if(ptr) {
    free(ptr);
    ptr = NULL;
}
```

- **Close** pattern: check the fd is valid, close, then reset to `-1`.

```c
if(fd >= 0) {
    close(fd);
    fd = -1;
}
```

## 9. Logging

- Report failures — never fail blind. Use the project logger, which emits the fixed
  structure:

```
[GAUSS] function_name: log content
```

- The `function_name` is filled automatically from `__func__` by the `gauss_log_*`
  macros, so callers only supply the message:

```c
gauss_log_error("allocation of %zu bytes failed", cap);
/* -> [GAUSS] gauss_buffer_alloc: allocation of 64 bytes failed */
```

## 10. Visual structure

- Do not cram unrelated logic together. When two parts of a function are clearly
  distinct steps, separate them with a blank line (or `\n\n` for a strong boundary)
  rather than packing them or wrapping them in stray braces.

## 11. Naming (UNIX style)

- `lower_snake_case` for functions, variables and file names.
- All public symbols are prefixed `gauss_` (types end in `_t`:
  `gauss_status_t`, `gauss_buffer_t`).
- `UPPER_SNAKE_CASE` for macros, enum constants and compile-time constants
  (`GAUSS_OK`, `GAUSS_LOG_MSG_MAX`).
- Internal (file-local) helpers are `static` and may drop the `gauss_` prefix; globals
  that must exist are `static` and named `g_gauss_*`.

---

## Quick reference skeleton

```c
gauss_status_t gauss_module_action(const uint8_t *in, size_t in_len, uint8_t *out) {
    gauss_status_t status = GAUSS_ERR;
    size_t i = 0;

    if(!in || !out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(in_len == 0) {
        gauss_log_error("empty input");
        return GAUSS_ERR_BAD_ARG;
    }

    for(i = 0 ; i < in_len ; i++) {
        out[i] = in[i];
    }

    status = GAUSS_OK;

    return status;
}
```
