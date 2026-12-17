# GAUSS — Testing Policy

Correctness is the whole point. A cipher that is subtly wrong produces output that
*looks* encrypted but interoperates with nothing and silently corrupts analysis — far
worse than a cipher that is simply absent. Therefore testing is a first-class part of
every contribution, not an afterthought.

## The rule

**A primitive is not "implemented" until it has passing unit tests.** For anything that
has a specification or reference implementation (every cipher, hash, MAC, KDF and
encoding), that means **known-answer tests (KATs) against the official published test
vectors**.

Concretely, each module `src/<area>/<thing>.c` ships a matching
`tests/test_<thing>.c`, `make check` runs it, and `make check-all` runs it clean under
AddressSanitizer and UndefinedBehaviorSanitizer (see "Sanitizers" below).

## What every primitive's tests must cover

1. **Known-answer vectors (mandatory).** Use the authoritative source, and cite it in
   the test file (a comment with the document/section). Examples:
   - AES: FIPS-197 worked example + NIST CAVP / SP 800-38A mode vectors.
   - DES/3DES: FIPS-81 / NIST vectors.
   - SHA-1/2: FIPS-180-4 examples + NIST CAVP (incl. the long/“million a’s” vector).
   - SHA-3/SHAKE: FIPS-202 vectors (and be explicit about SHA-3 vs Keccak padding —
     this is a classic source of confusion, so test both intent and output length).
   - HMAC: RFC 2104 / RFC 4231 vectors.
   - RC4: the well-known published key/keystream vectors.
   - RSA / ECC / DH: deterministic vectors (fixed keys/nonces) from the relevant
     standard; never rely on random values in a KAT.
   - Encodings: RFC 4648 for base16/32/64; cite the source for base58/85/91.

2. **Round-trip.** `decode(encode(x)) == x` / `decrypt(encrypt(x)) == x` over varied
   inputs, including empty input and non-block-aligned lengths.

3. **Edge cases.** Empty input, single byte, exactly one block, block boundary ±1,
   maximum sane sizes, all-zero and all-0xff inputs.

4. **Error paths.** NULL arguments, zero/short buffers, invalid key/IV lengths, bad
   padding — assert the correct `GAUSS_ERR_*` is returned (not a crash, not `GAUSS_OK`).

5. **In-place operation** where the API permits `dst == src`.

6. **Variant disambiguation.** Where a name is ambiguous (SHA-3 bit-lengths, the many
   Vigenère variants, PKCS#1 v1.5 vs OAEP, etc.), test each variant separately so the
   distinction is pinned by a test, not just a comment.

## Conventions

- No external test framework — the in-repo harness pattern (see
  `tests/test_foundation.c`) is: an `expect(condition, "description")` helper that logs
  failures and sets a counter; `main` returns non-zero if any check failed.
- Tests must be deterministic and must pass under the project's strict warning set.
- When a bug is found, add a regression test that fails before the fix and passes after,
  before closing it out.
- Keep vectors readable: name them, and group by source.

## Running

```sh
make check        # plain build: builds and runs every tests/test_*.c, stops on first fail
make check-asan   # rebuild + run under AddressSanitizer + UBSan
make check-ubsan  # rebuild + run under UndefinedBehaviorSanitizer only
make check-san    # both sanitizer passes
make check-all    # plain, then both sanitizer passes — the full gate
```

## Sanitizers are part of "passing" (required)

A green `make check` proves the code computes the right answer. It does **not** prove the
code is free of memory corruption, leaks, out-of-bounds access, use-after-free, signed
integer overflow, bad shifts or other undefined behaviour — and in a crypto/cryptanalysis
library those are exactly the bugs that are catastrophic and invisible in ordinary runs.

Therefore **a change is not done until `make check-all` is clean.** `make check-asan`
(AddressSanitizer + UBSan) and `make check-ubsan` rebuild the whole suite with
`-fsanitize=…​ -fno-sanitize-recover=all`, so any finding aborts the test with a non-zero
exit and fails the build. Developers are encouraged to run `make check-asan` constantly
during development, not just at the end.

What the sanitizers catch here:
- **ASan** — heap/stack buffer overflows, use-after-free, double-free, and (via
  LeakSanitizer at exit) memory leaks. Especially important for the malloc-heavy bignum,
  primes and factoring code and for the ownership-transfer `_alloc` API.
- **UBSan** — signed integer overflow/underflow, shifts past the width, misaligned or
  null pointer use, and other UB.

Note: unsigned wraparound is *defined* behaviour in C and is used intentionally (hashing,
rotations, modular limb arithmetic), so UBSan does not and should not flag it. Where a
real overflow must be prevented (sizes, capacities), the code checks it explicitly and
returns `GAUSS_ERR_OVERFLOW`.

CI (when added) runs `make check-all` on a clean build; a warning, a failing check, or
any sanitizer finding is a red build.
