---
name: jasmin
description: Write, debug, optimize and verify Jasmin code (the Jasmin language for high-assurance, constant-time cryptography), especially for the Arm Cortex-M4 (-arch arm-m4). Use when a task involves .jazz files, jasminc or jasmin-ct, Jasmin compiler errors, constant-time checks, register allocation or spilling problems, or implementing crypto primitives (ChaCha20, field arithmetic mod 2^255-19, Ed25519/Curve25519/Ristretto) in Jasmin.
---

# Jasmin (arm-m4 focus)

Jasmin is a low-level language for cryptographic code: C-like syntax, but the
programmer decides what lives in registers and on the stack, and the compiler
(`jasminc`) emits assembly almost line by line. `jasmin-ct` checks that code is
constant time. This skill was built from real work with Jasmin 2025.06.3 on an
STM32F4 (Cortex-M4); the x86-64 backend differs in details (see
`references/arm-m4.md`).

## Workflow

1. **Read the interface first**: the C header / wrapper that calls the export
   functions, and the tests. Export signatures are fixed; everything else is free.
2. **Write a correct, simple version** before optimizing. Compile early:
   `jasminc -arch arm-m4 -o out.s file.jazz`.
3. **Fix compiler errors with `references/errors.md`** (exact messages and fixes).
4. **Test** on the target, in QEMU, or with the qemu-arm user-mode harness in
   `references/testing.md` (no board needed).
5. **Make it constant time**: no branch and no memory index may depend on a
   secret. Annotate export functions with `#[ct = "..."]` and run
   `jasmin-ct --arch arm-m4 file.jazz` (no output = pass). See
   `references/constant-time.md`.
6. **Optimize** with `references/patterns.md`: unrolling, walking pointers,
   barrel-shifter folding (lazy rotation), UMAAL multiplication, carry chains,
   register budgeting.
7. **Measure** cycles on the board; estimate with instruction counting
   (`references/testing.md`) when no board is available.

## The ten rules that prevent most errors on arm-m4

1. Only **14 registers** (r0-r12, lr). Jasmin does **not** spill automatically:
   more than 14 live values = "no more free register". Park values in `stack`
   variables (or `#spill`/`#unspill`, or compile with `-auto-spill`).
2. An address is `[base + reg*scale]` **or** `[base + constant]`, never both
   ("address computation is too complex"). Walk a pointer (`p += 16`) instead.
3. `for` loops are **always unrolled** (index is `inline int`); `while` is a real loop.
4. Values live across a **call to a local `fn`** must be on the stack; the callee
   may use every register.
5. Arrays are **values**. After `r_s = r;` and any write through `r`, re-save
   `r_s = r;` before `r = r_s;`, else "region ... is partial".
6. A call's **output array must not also be an input** ("writable reg ptr are not
   disjoint"); use a temporary.
7. Passing the **same array twice** to one `fn` can force two parameters into one
   register ("conflicting variables ... must be merged"): add a separate function
   (e.g. `sqr` calling an `inline fn` body with `(a, a)`).
8. Many constants are not ARM immediates (`x &= 0x7fffffff` fails; `MUL` takes no
   immediate). Load the constant into a register, or use shifts / masks.
9. **Global arrays** are read PC-relative (±4 KB). Large export functions far from
   the data fail in the assembler ("offset out of range"): read globals inside a
   small local `fn`.
10. Only the **second operand** of an ARM instruction goes through the barrel
    shifter: `a = a + (b >>r 7)` is one instruction, `a = (a >>r 7) + b` is not.

## Quick syntax reference

```jasmin
param int N = 8;                       // compile-time constant
u32[N] g = { 1, 0, 0, 0, 0, 0, 0, 0 }; // global (read-only) data

inline fn helper(reg u32 a, reg u32 b) -> reg u32 { a += b; return a; }

fn local(reg ptr u32[N] r, reg ptr u32[N] a) -> reg ptr u32[N] {
    reg u32 t; inline int i;
    for i = 0 to N { t = a[i]; r[i] = t; }      // unrolled copy
    return r;
}

#[ct = "secret * public -> secret"]
export fn entry(reg ptr u32[N] r, reg u32 len) -> reg ptr u32[N] {
    stack u32[N] tmp;  stack ptr u32[N] r_s;  reg u32 x;
    r_s = r;                    // save pointer before calls
    tmp = local(tmp, g);
    r = r_s;
    x = [len + 4];              // raw memory load (u32)
    x = x <<r 16;               // rotate -> ROR
    r[0] = x;
    return r;
}
```

More: `references/syntax.md`.

## Reference files

| File | Read when |
|---|---|
| `references/syntax.md` | writing or reading Jasmin code |
| `references/arm-m4.md` | targeting Cortex-M4: registers, addressing, intrinsics, cycle costs |
| `references/errors.md` | any compiler / assembler / checker error |
| `references/constant-time.md` | secrets, `jasmin-ct`, `#[ct]` annotations, removing timing leaks |
| `references/patterns.md` | optimizing: ChaCha20-style ARX, big-number field arithmetic, scalar multiplication |
| `references/testing.md` | testing without hardware, counting cycles, building jasminc without Nix |
| `examples/` | small, complete, compiling examples |

## Teaching mode

If the user is learning (course work, oral exam ahead), explain one concept at a
time, let them write the code first, and give structured feedback. Jasmin
courses usually require students to declare AI help and to explain every line
of their code.
