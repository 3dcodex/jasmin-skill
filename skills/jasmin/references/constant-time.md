# Constant-time Jasmin and `jasmin-ct`

## The rule

Execution time must not depend on secrets. In practice:

1. No `if` / `while` condition depends on a secret.
2. No memory address or array index depends on a secret.
3. Variable-time instructions are avoided (on the Cortex-M4, UDIV/SDIV; MUL/UMULL/UMAAL are constant time).

Public data (lengths, a public point, loop counters, return codes of public
checks) may be branched on.

## Annotating export functions

```jasmin
#[ct = "secret * public -> secret"]
export fn f(reg ptr u32[8] out, reg u32 len) -> reg ptr u32[8] { ... }
```

One type per argument, in order, then the results (`-> ()` for none). Then:

```sh
jasmin-ct --arch arm-m4 file.jazz      # no output = pass
```

Local functions are checked through their callers; no annotation needed.

What counts as public in key exchange: the output of a scalar multiplication is
returned as secret; a decoding/validation flag of a *public* input point is
public, so branching on it is fine.

## Replacing branches with masks

Conditional move (`if (b) x = y;` with secret bit `b` ∈ {0,1}):

```jasmin
m = -b;              // 0 or 0xffffffff
t = x ^ y;
t &= m;
x ^= t;              // x = b ? y : x
```

Apply to every limb of a field element / every coordinate of a point.

Conditional swap: `t = (x ^ y) & m; x ^= t; y ^= t;`.

Select from a table without a secret index: loop over **all** entries, compare
the index with each position using arithmetic (`d = i ^ k; eq = ((d - 1) >> 31)`
style, all in registers), and cmov the entry in.

Conditional subtraction of a modulus ("freeze"): subtract with a borrow chain,
turn the final borrow into a mask with `#SBC(zero, zero, cf)`, then add back
`p & mask`, or select between the two results with the cmov above.

Never write `if (bit == 1) { ... }` on a secret bit — even if both branches
"do the same amount of work", the branch itself leaks and jasmin-ct rejects it.

## Scalar multiplication pattern

Double-and-add-always: in every iteration compute both the doubled point and
the doubled-plus-added point, then cmov based on the secret scalar bit. The
loop count is fixed (all bit positions), the bit is read with public indexing
(byte index = position/8 is public), and only arithmetic depends on the bit.

## Typical leaks found by jasmin-ct

- A helper that looked harmless (`cmov` written with `if`).
- An early `return` / break when a value is zero.
- Indexing `table[secret]`.
- A `while (x != 0)` normalisation loop.

## Checking the checker

Deliberately keep a leaky variant (e.g. a branching cmov) and confirm that
`jasmin-ct` reports it. That shows the annotation is really covering the code
path.
