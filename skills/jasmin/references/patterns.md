# Optimization patterns (Cortex-M4)

## General

- **Unroll** with `for` (free at runtime, costs code size). Fully unroll small
  fixed loops (rounds, limbs); keep big outer loops (blocks, scalar bits) as `while`.
- **Walk pointers** instead of index arithmetic: `x = [p + 0]; y = [p + 4]; ... p += 16;`.
- **Keep the hot state in registers.** With 14 registers, a 16-word state does
  not fit: keep 14 and swap 2 through the stack at fixed points, or keep
  pointers / counters on the stack instead of the state.
- **Load early, store late**; consecutive LDRs pipeline (1 extra cycle each).
- **Avoid calls in the inner loop** unless register pressure forces it; `inline fn`
  copies the body.
- Count before you optimize: one ARX quarter-round is ~12 instructions; a
  16-word block has ~16 loads/stores of overhead.

## ARX ciphers (ChaCha-style)

- Rotations are free when folded into the next instruction's second operand
  (barrel shifter). **Lazy rotation:** instead of `d ^= a; d = d <<r 16;`, keep
  `d` stored as "rotated by an extra k", and apply the pending rotation in the
  next `a = a + (d >>r k)` or `x = y ^ (d >>r k)`. Track per row which
  rotation is pending; fix them all at the end of the block (or pre-rotate the
  input once).
- Column and diagonal rounds use the same quarter-round with different words;
  write one `inline fn qr(...)` and call it with different array elements so the
  compiler renames instead of moving data.
- Block function: copy the input state, run the rounds, add the input state,
  store. Keep the counter word in memory and increment it per block.
- Partial last block: compute a full keystream block into a stack buffer and
  XOR byte by byte (`q = buf; k = (32u) q[:u8 i];`).

## Big-number field arithmetic (e.g. p = 2^255 - 19)

- **Radix 2^32, 8 limbs** suits the M4 (`UMAAL` does `a*b + c + d` into 64 bits
  without overflow).
- Keep elements **weakly reduced** (< 2^256, not necessarily < p) between
  operations; fully reduce ("freeze") only when encoding / comparing.
- Reduction mod 2^255-19 from a 512-bit product: `2^256 ≡ 38 (mod p)`, so
  `lo + 38*hi` (UMAAL again), then fold the last carry with another `*38`.
- **Addition**: `#ADDS` + 7 × `#ADCS`, then add `38 & -carry` (twice to be safe).
- **Subtraction**: `#SUBS` + 7 × `#SBCS`, borrow mask via `#SBC(z, z, cf)`, then
  subtract `38 & mask` (or add 2p first to stay non-negative).
- **Multiplication**: product scanning or operand scanning with UMAAL; the
  8×8 schoolbook is 64 UMAAL. A separate **squaring** routine avoids the aliasing
  error and can save multiplications.
- **Inversion / square roots**: fixed addition chains (`nsqr` = n squarings in a
  `while` loop with a public counter), constant time by construction.
- Encode/decode: little-endian bytes ↔ limbs; clear bit 255 on decode with
  `x <<= 1; x >>= 1;` (0x7fffffff is not an immediate).

## Elliptic-curve scalar multiplication

- Twisted Edwards (Ed25519) in **extended coordinates (X:Y:Z:T)** with the
  complete addition law: no special cases, no branches.
- Doubling with the dedicated formula (4M + 4S) is cheaper than adding P+P.
- Ladder: fixed 255 iterations of `k = 2k; k2 = k + P; k = cmov(k, k2, bit)`.
- Base-point multiplication can use precomputed tables, but every table lookup
  must scan the full table with masks.
- Ristretto encoding: an inverse square root (`pow2523`), a few cmovs on
  `isnegative`, and a final freeze; decoding returns a public success flag.

## Typical cycle numbers to sanity-check against (Cortex-M4)

| Operation | Ballpark |
|---|---|
| 32-bit ARX quarter-round | ~12-16 cycles |
| ChaCha20 64-byte block, fully unrolled, lazy rotation | ~1,000-1,100 cycles |
| 255-bit mul (UMAAL, radix 2^32) | ~150-250 cycles |
| 255-bit inversion (addition chain) | ~50k cycles |
| X25519 / Ed25519-style variable-base scalarmult, straightforward | ~2-3 M cycles; state of the art ~600k |
