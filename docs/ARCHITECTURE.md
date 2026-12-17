# GAUSS — Architecture

## Layer model

gauss is built bottom-up. Each layer may depend only on layers below it, never sideways
into a sibling's internals and never upward. This is what lets the cryptanalysis layer,
built last, treat every primitive uniformly.

```
            ┌─────────────────────────────────────────────┐
  L4        │  analysis/  cryptanalysis: identify, attack,  │
            │             bruteforce, entropy, factoring    │
            └─────────────────────────────────────────────┘
            ┌─────────────────────────────────────────────┐
  L3        │  impl/      protocol & format specifics:      │
            │             openssl, tls, openpgp, ...        │
            └─────────────────────────────────────────────┘
            ┌─────────────────────────────────────────────┐
  L2        │  classical/ symmetric/ hash/ asymmetric/ pq/  │
            │             the algorithms themselves         │
            └─────────────────────────────────────────────┘
            ┌─────────────────────────────────────────────┐
  L1        │  math/      encoding/   util/                 │
            │  modexp,    hex/base*,   bits, logic ops,     │
            │  bignum     url, ...     string helpers       │
            └─────────────────────────────────────────────┘
            ┌─────────────────────────────────────────────┐
  L0        │  core/      types/status, logging, buffers    │
            └─────────────────────────────────────────────┘
```

### Design principle: keep the bottom flexible

The lowest layers must make as few assumptions as possible, so the layer directly above
stays flexible. Two concrete commitments:

- **Explicit byte order everywhere.** Word load/store helpers name their endianness
  (`gauss_load_be32` / `gauss_load_le32`); nothing silently depends on host byte order.
- **Format-agnostic encodings.** The same logical value (e.g. a hex string) appears in
  the wild in many surface forms — `\x01\x44`, `0x0144`, `01:44`, `0144`, with or
  without whitespace and separators. Encoding decoders will accept a *family* of input
  shapes and expose the surface form as options, rather than hard-coding one. This is a
  primary reason the project exists in C at this level of detail.

## Status of layers

- **L0 core — started.** `types`/`status`, `log`, `buffer` are implemented and tested.
- **L1 util — started.** `bits` (rotations, endian load/store, byte logical ops) and
  `bitops` (all 16 boolean fns via truth table, popcount/parity, Hamming distance,
  clz/ctz, bit reversal, bswap, buffer bit indexing + shift/rotate, constant-time
  compare/select, repeating-key XOR, GF(2) carryless multiply) — KAT-tested. `prng`: the
  deterministic (non-crypto) PRNG zoo — LCG (+ Knuth MMIX), MINSTD, xorshift 32/64,
  xoshiro256**, xoroshiro128+, SplitMix64, PCG32, MT19937 and MT19937-64 — as bit-exact
  cryptanalysis targets, KAT-verified against the canonical reference streams. Still to
  come: string helpers.
- **L1 encoding — done (first pass).** `baserepr` (flexible per-byte binary/octal/
  decimal/hex with configurable prefixes/separators/case/padding and a tolerant decoder),
  RFC 4648 `base64` (standard + URL-safe) and `base32`, `base58` (Bitcoin alphabet),
  `base85` (Ascii85), `base91` (basE91), `url` (RFC 3986 percent-encoding, + form mode),
  a general `radix`-N big-integer codec (any base 2..64, + base36/base62), `base32ext`
  (base32hex + Crockford), `base45` (RFC 9285), `z85` (ZeroMQ), `leb128` (LEB128/VLQ
  varints) and `cescape` (C-string escaping), all with KAT unit tests.
- **L0 random — started.** `core/random`: `gauss_random_bytes`, the single CSPRNG entry
  point (reads /dev/urandom, fails loud), plus unbiased `random_below` / `random_between`
  and a Fisher-Yates `shuffle`. Everything that needs randomness draws here.
- **L1 math — started.** `bignum` (arbitrary-precision unsigned integers): add/sub/mul,
  bit shifts, binary-long-division divmod/mod, square-and-multiply modexp, gcd and
  modular inverse (modular extended Euclid), plus big-endian byte conversion.
  `primes`: random bignums (`rand_bits`, `rand_range`), Miller-Rabin primality (with
  small-prime trial division) and prime generation. `numtheory`: extended gcd (Bezout),
  lcm, binary (Stein) gcd, Jacobi/Legendre symbols, integer sqrt + perfect-square test,
  modular square root (Tonelli-Shanks with a p≡3 mod 4 fast path), and pairwise CRT.
  `factor`: Fermat, Pollard rho and Pollard p-1 single-factor finders, full prime
  factorization, and Euler's totient φ(n). All KAT-tested: textbook RSA
  encrypt/decrypt round-trip, the RSA private exponent via modinv, Carmichael and
  no-small-factor composites via Miller-Rabin, generated primes, the Wikipedia Jacobi
  example, Tonelli-Shanks roots, and RSA-style φ via factorization. Still to come: fast
  modular reduction (Montgomery/Barrett) for RSA-sized performance, and heavier
  factoring (ECM, quadratic sieve).
- **L2–L4 — planned.** See the roadmap below.

## Algorithm roadmap

Grouped as CryptoVenom grouped them, extended. Order within a group is rough priority
(weak/outdated algorithms first — they are what bad-OPSEC targets actually use).

- **Encoding:** hex (multi-format), base16/32/64, base58, base85, base91, octal,
  decimal, binary, URL, rot-x.
- **Classical:** caesar/rot-x, atbash, affine, vigenere (+ beaufort, gronsfeld, porta,
  autokey, running-key variants), vernam, substitution, playfair, polybius, bifid,
  foursquare, columnar/rail-fence transposition, ADFGX/ADFGVX, baconian, morse, enigma.
- **Symmetric:** xor cipher, rc4, des, 3des, rc2, blowfish, cast, twofish, aes
  (+ modes: ecb, cbc, ctr, cfb, ofb, gcm; + padding schemes).
- **Hash / MAC / KDF:** md2/4/5, sha-1, sha-224/256/384/512, sha-3/shake, ripemd,
  blake2, hmac, and crypt/password hashes (bcrypt, scrypt, argon2, the unix crypt
  family, NT/LM, DB/LDAP/cisco formats) as a later sub-project.
- **Asymmetric:** rsa (pkcs#1 v1.5 + oaep), diffie-hellman, dsa, ecc.
- **Post-quantum:** lattice-based KEM/signature schemes (e.g. ML-KEM / ML-DSA family).
- **Implementations (L3):** how the above are framed by openssl, tls, openpgp, etc.

## Cryptanalysis (L4), later

Where CryptoVenom stopped (it had only a hash bruteforcer and prime factoring), gauss
aims to go: algorithm/format identification, entropy analysis, classical-cipher
solvers, key/keyspace search for weak primitives, and factoring/discrete-log tooling —
all built on the tested primitives below it. Scoped and designed once the foundation is
solid.
