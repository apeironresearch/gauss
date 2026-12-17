# gauss

A low-level cryptography and **cryptanalysis** toolkit in plain C (C11), with no
external crypto dependencies. Built for real-world analysis — offensive (law
enforcement, intelligence) and defensive (security firms, auditors) — rather than CTF
puzzles.

It reimplements classic, modern, hash and (eventually) post-quantum primitives from the
ground up, as a thoroughly tested low-level foundation on which higher abstraction
layers and real cryptanalysis are built. Spiritual successor to
[CryptoVenom](https://github.com/lockedbyte/cryptovenom), rebuilt in C and aimed well
past encode/encrypt/hash into actual analysis.

## Status

Early foundation. Implemented and tested:

- **core** — status codes, `[GAUSS]`-structured logging, growable byte buffers.
- **util/bits** — bit rotations, explicit-endianness word load/store, and byte-wise
  logical ops (XOR/AND/OR/NOT/NAND/NOR/XNOR).
- **util/bitops** — full bit toolkit: all 16 boolean functions (truth-table applicator),
  popcount/parity, Hamming distance, clz/ctz, bit reversal, byte swap, buffer bit
  indexing + shift/rotate, constant-time compare/select, repeating-key XOR, GF(2) clmul.
- **encoding** — flexible per-byte radix representation (`baserepr`: binary/octal/
  decimal/hex, tolerant of `\x01\x44`, `0x0144`, `01:44`, … surface forms), RFC 4648
  base64 (standard + URL-safe) and base32, base58 (Bitcoin), base85 (Ascii85), base91,
  URL percent-encoding, a general radix-N big-integer codec (any base 2..64, with base36
  and base62 presets), base32hex + Crockford base32, base45 (RFC 9285), Z85, LEB128/VLQ
  variable-length integers, and C-string escaping.
- **math/bignum** — arbitrary-precision unsigned integers: add/sub/mul, shifts,
  divmod/mod, modular exponentiation, gcd, modular inverse, big-endian byte conversion
  (the arithmetic core for RSA/DH/DSA/ECC).
- **math/primes** — random bignums, Miller-Rabin primality and prime generation, over a
  single CSPRNG entry point (**core/random**).
- **math/numtheory** — extended gcd (Bezout), lcm, binary gcd, Jacobi/Legendre symbols,
  integer sqrt, modular square root (Tonelli-Shanks), and pairwise CRT.
- **math/factor** — Fermat / Pollard rho / Pollard p-1 factor finders, full prime
  factorization, and Euler's totient φ(n) (the RSA-cryptanalysis core).
- **util/prng** — deterministic, bit-exact (non-crypto) PRNGs as cryptanalysis targets:
  LCG (+ Knuth MMIX), MINSTD, xorshift 32/64, xoshiro256**, xoroshiro128+, SplitMix64,
  PCG32, MT19937 and MT19937-64 — KAT-verified against the canonical reference streams.
- **core/random** — the single CSPRNG entry point (`/dev/urandom`), plus unbiased
  `random_below` / `random_between` and a Fisher-Yates `shuffle`.

Everything else (classical/symmetric/hash/asymmetric/post-quantum
algorithms, protocol specifics, cryptanalysis) is on the roadmap — see
[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

## Build

```sh
make           # build libgauss.a and the test binaries
make check     # build, then run all unit tests
make clean
```

Requires a C11 compiler and `make`. Nothing else. The build is kept warning-free under a
strict warning set.

## Developing

- **Coding style:** [`docs/CODING_STYLE.md`](docs/CODING_STYLE.md) — strict and
  defensive; follow it exactly.
- **Testing:** [`docs/TESTING.md`](docs/TESTING.md) — every primitive ships with unit
  tests, including known-answer tests against official vectors.
- **Architecture & roadmap:** [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).
- Project-wide guidance for contributors and AI sessions: [`CLAUDE.md`](CLAUDE.md).

## Scope

gauss is for authorized security work, research and education. Implementing cipher
primitives and analyzing weak or outdated cryptography (RC4, DES, classical ciphers,
etc.) is standard defensive and forensic practice.
