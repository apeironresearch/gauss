# GAUSS — Coverage Catalog

This is the framework's completeness target. gauss is meant to be an *exhaustive*
math/crypto toolkit, not a minimal set of helpers for one algorithm. This file is the
honest map of what exists versus what a complete framework should contain, so no session
mistakes "enough to proceed" for "done".

Legend: `[x]` implemented + tested · `[~]` partial · `[ ]` planned.
A `(dep: …)` note marks items that need another layer first.

---

## 1. Encodings

### Done
- [x] baserepr: per-byte radix 2/8/10/16 with flexible prefixes/separators/case/padding
- [x] base32 (RFC 4648)
- [x] base64 (RFC 4648 standard + URL-safe)
- [x] base58 (Bitcoin alphabet)
- [x] base85 / Ascii85 (btoa variant)
- [x] base91 (basE91)
- [x] URL percent-encoding (RFC 3986 + form mode)
- [x] general radix-N big-integer base conversion (any 2..64, arbitrary alphabet) (radix)
- [x] base36, base62 (alphanumeric, over the radix-N engine)                      (radix)
- [x] base32hex (RFC 4648 §7) and Crockford base32 (I/L/O/U folded)            (base32ext)
- [x] base45 (RFC 9285)                                                          (base45)
- [x] z85 (ZeroMQ, RFC 32/Z85)                                                    (z85)
- [x] LEB128 unsigned/signed + VLQ (variable-length integers)                  (leb128)
- [x] C-string escape / unescape (\n, \ooo octal, \xNN) — pairs with baserepr   (cescape)

### Planned
- [ ] base16 canonical wrapper (RFC 4648 §8) — currently via baserepr hex
- [ ] the RFC 1924 base85 variant (IPv6)
- [ ] base58check (base58 + 4-byte checksum)              (dep: sha-256)
- [ ] bech32 / bech32m (BIP-173/350, SegWit)
- [ ] crypt(3) base64 ("./0-9A-Za-z" ordering)            (dep: used by password hashes)
- [ ] PEM framing (base64 + ----- headers)
- [ ] OpenPGP radix-64 (base64 + CRC-24)                  (dep: crc24)
- [ ] ASN.1 DER integer + length encoding                (needed by RSA/X.509/signatures)
- [ ] quoted-printable, uuencode / xxencode, yEnc (MIME / Usenet)
- [ ] HTML entity / XML escaping
- [ ] punycode (RFC 3492, IDN)
- [ ] BCD / packed BCD, Gray code
- [ ] legacy charsets: Baudot/ITA2, EBCDIC

## 2. Logical / bit operations

### Done
- [x] byte-wise XOR, AND, OR, NOT, NAND, NOR, XNOR (util/bits)
- [x] word rotations rotl/rotr 32/64 (util/bits)
- [x] explicit-endianness word load/store 32/64 (util/bits)
- [x] ANDNOT (a&~b), ORNOT (a|~b), and a generic 16-function applicator (any 2-input
      boolean function by truth table) — "every possible logical op" in one primitive
- [x] popcount / Hamming weight (word + buffer), parity (32/64)
- [x] Hamming distance (buffer) — core cryptanalysis tool
- [x] count leading / trailing zeros (clz/ctz 32/64)
- [x] bit reversal (8/32/64), byte swap (bswap 32/64), nibble swap
- [x] buffer bit shift left/right, buffer bit rotate left/right
- [x] get / set / clear / toggle a bit in a byte buffer (MSB-first numbering)
- [x] constant-time equality + conditional select (side-channel-safe)
- [x] XOR with a repeating key (Vigenere-XOR)
- [x] GF(2) carryless multiply (clmul) — for GHASH / AES-GCM

(All of the above in util/bitops, KAT-tested incl. cryptopals Hamming-distance and
repeating-key-XOR vectors.)

### Planned
- [ ] bit interleaving (Morton), running/prefix XOR, saturating byte add — niche

## 3. Prime / number-theory operations

### Done
- [x] Miller-Rabin primality (+ small-prime trial division)
- [x] prime generation (random, full bit length, odd)
- [x] gcd, modular inverse, modular exponentiation (in bignum)
- [x] extended gcd (with Bezout coefficients), lcm, binary (Stein) gcd  (numtheory)
- [x] Jacobi symbol, Legendre symbol                                    (numtheory)
- [x] integer sqrt, perfect-square test                                 (numtheory)
- [x] modular square root (Tonelli-Shanks; p≡3 mod 4 fast path)         (numtheory)
- [x] Chinese Remainder Theorem (pair)                                  (numtheory)
- [x] Euler totient φ(n)                                                (factor)
- [x] factorization: trial division, Fermat, Pollard rho, Pollard p-1   (factor)

### Planned
- [ ] Kronecker symbol (Jacobi extended to even/negative n)
- [ ] nth root, general perfect-power test
- [ ] CRT over a list of moduli (currently pairwise only)
- [ ] Carmichael λ(n), divisor/sigma functions                          (dep: factoring)
- [ ] factorization: ECM, quadratic sieve (larger moduli)
- [ ] next_prime / prev_prime, segmented Sieve of Eratosthenes, primorial, π(x)
- [ ] safe primes (DH), strong primes (RSA), Sophie Germain primes
- [ ] more tests: Fermat, Solovay-Strassen, Baillie-PSW, Lucas / Lucas-Lehmer,
      deterministic MR for small n
- [ ] discrete log: baby-step/giant-step, Pollard rho for dlog, Pohlig-Hellman
- [ ] continued fractions (Wiener's attack on RSA), primitive roots / element order
- [ ] fast modular reduction: Montgomery, Barrett (performance, noted in ARCHITECTURE)

## 4. Number generation

### Done
- [x] gauss_random_bytes — OS CSPRNG via /dev/urandom (the single entropy entry point)
- [x] random bignum: rand_bits, rand_range (rejection-sampled)
- [x] deterministic (non-crypto) PRNGs — cryptanalysis targets, bit-exact        (prng):
      LCG (generic mod 2^64 + Knuth MMIX preset), MINSTD/Park-Miller, xorshift 32/64,
      xoshiro256**, xoroshiro128+, SplitMix64, PCG32, MT19937, MT19937-64
- [x] helpers: rand_below (unbiased), rand_between, Fisher-Yates shuffle          (random)

### Planned
- [ ] more entropy sources: getrandom(2)/getentropy, RDRAND/RDSEED, with fallback chain
- [ ] NIST SP 800-90A DRBGs: HMAC-DRBG, Hash-DRBG, CTR-DRBG         (dep: hash / cipher)
- [ ] ChaCha20 / AES-CTR CSPRNG                                     (dep: cipher)
- [ ] more non-crypto PRNGs: glibc/BSD random(3), KISS, middle-square Weyl
- [ ] Fortuna / Yarrow style entropy accumulation + reseeding
- [ ] uniform element of Z_n* (helper)
- [ ] discrete Gaussian / rejection sampling                       (dep: lattice PQ)
- [ ] entropy estimation (analysis side)

---

## Build order / dependencies

Independent now (no hash/cipher needed): all of §2 logical ops, most of §3 number theory
and factoring, §1 pure encodings and the general radix-N converter, §4 deterministic
PRNGs and random helpers. These are being built first.

Blocked on later layers: anything marked `(dep: …)` — base58check/PEM/PGP framing and the
crypt(3) alphabet wait on the hash layer; the DRBGs and stream-cipher CSPRNGs wait on the
hash/cipher layers; discrete-Gaussian sampling waits on the post-quantum work.
