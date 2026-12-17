# CLAUDE.md — gauss

Guidance for any Claude (or human) session working in this repository. Read it before
writing code.

## What gauss is

gauss is a low-level cryptography and **cryptanalysis** toolkit written in plain C
(C11), with no external crypto dependencies. It is aimed at real-world analysis work —
offensive (law enforcement, intelligence) and defensive (security firms, auditors) —
not CTF puzzles. The spiritual predecessor is CryptoVenom (a Python encode/encrypt/hash
toolkit); gauss reimplements the primitives from the ground up in C and will go
further into actual cryptanalysis, which CryptoVenom barely touched.

The design is **layered**: a thoroughly tested low-level foundation (primitives,
encodings, math, bit/logic helpers), then higher abstraction layers built on top, then
cryptanalysis built on those. Keep the lowest layers as flexible and assumption-free as
possible so the layer above can stay flexible too.

## Non-negotiable rules

1. **Coding style:** follow [`docs/CODING_STYLE.md`](docs/CODING_STYLE.md) exactly. It
   is strict and defensive on purpose. Match existing code in `src/` when unsure.
2. **Testing:** follow [`docs/TESTING.md`](docs/TESTING.md). Every primitive —
   especially every cipher, hash and encoder — MUST ship with unit tests, including
   **known-answer tests (KATs) against the published standard test vectors**. A
   primitive without passing KATs is not considered implemented. A silently wrong
   cipher is worse than a missing one. Tests must also pass clean under the sanitizers
   (`make check-all`): correct answers are necessary but not sufficient.
3. **No silent failure:** validate arguments first, check every meaningful return
   value, log failures via the `[GAUSS] function_name: ...` logger.
4. **No weird dependencies:** standard C library only, unless a dependency is discussed
   and agreed first.

## Build & test

```sh
make           # build libgauss.a and all test binaries
make check     # build, then run every test binary; fails on first failing check
make check-all # plain + AddressSanitizer/UBSan + UBSan passes — the full gate
make clean
```

The warning set is intentionally strict (`-Wall -Wextra -Wpedantic -Wshadow
-Wconversion -Wsign-conversion`). Keep the build **warning-free**.

A change is not done until **`make check-all` is clean** — it reruns the whole suite
under AddressSanitizer + UndefinedBehaviorSanitizer, so correctness *and* the absence of
memory corruption / leaks / undefined behaviour are both proven. Run `make check-asan`
often while developing. See [`docs/TESTING.md`](docs/TESTING.md).

## Layout

```
src/
  core/      status codes, logging, byte buffers  (foundation of everything)
  util/      bit/word ops, logical ops, (soon) string + encoding helpers
  math/      (planned) modular arithmetic, bignum, primality — for RSA/ECC/DH
  encoding/  (planned) hex / base16/32/58/64/85/91, octal, binary, url, ...
  classical/ (planned) caesar, rot-x, vigenere (+ variants), ...
  symmetric/ (planned) rc4, des/3des, aes, blowfish, ... (+ modes)
  hash/      (planned) md5, sha-1, sha-2, sha-3, hmac, ...
  asymmetric/(planned) rsa, dh, dsa, ecc
  pq/        (planned) lattice-based and other post-quantum schemes
  impl/      (planned) protocol/format specifics: openssl, tls, openpgp, ...
  analysis/  (planned) cryptanalysis — built last, on top of the above
tests/       one test_*.c per module; built and run by `make check`
docs/        CODING_STYLE.md, TESTING.md, ARCHITECTURE.md
```

See [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) for the layer model and the
algorithm roadmap.

## Conventions recap

- Public symbols are prefixed `gauss_`; types end in `_t`.
- Status is a `gauss_status_t` (`GAUSS_OK` == 0, errors negative).
- Headers are included by path from `src/` (e.g. `#include "core/buffer.h"`).
- One concern per module; keep the lowest layer free of higher-layer assumptions.
