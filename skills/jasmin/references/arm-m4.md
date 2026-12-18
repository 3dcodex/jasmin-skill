# Jasmin on the Arm Cortex-M4 (`-arch arm-m4`)

Output is Thumb-2 assembly (`.thumb`, `.syntax unified`). The warning
"support of the ARMv7 architecture is experimental" is normal.

## Registers

- 16 registers: r0-r12, sp (r13), lr (r14), pc (r15).
- Jasmin can allocate **14**: r0-r12 and lr. Export functions save/restore
  callee-saved registers themselves.
- **No automatic spilling.** If more than 14 values are live at one point,
  compilation fails. Options:
  - keep some values in `stack` variables and reload them,
  - `() = #spill(x); ... () = #unspill(x);`,
  - mark variables `#[spill]` and compile with `-auto-spill` (or `-auto-spill-all`);
    not optimized, and not for register arrays.
- Pointers count too: a `reg ptr` or address live across a long computation uses
  a register. Save them in `stack ptr` / `stack u32` variables.
- A call to a local `fn` may clobber every register: whatever must survive the
  call has to be on the stack.

## Addressing

| Works | Does not work |
|---|---|
| `[p + 12]` (base + constant) | `[p + 4*i + 8]` (base + scaled register + constant) |
| `[p + 4*i]` (base + scaled register) | `st[:u8 i]` on a **stack** array (sp + constant + register) |
| `q = st; x = (32u) q[:u8 i];` | |

Unaligned 32-bit LDR/STR are allowed on the M4 (not LDRD/STRD/LDM/STM).

## Immediates

- Data-processing immediates must be ARM "modified immediates"
  (an 8-bit value rotated). `0xff`, `0xff00`, `0xffffffed` (via MVN) work;
  `0x7fffffff` does not for AND. Load into a register or use `x <<= 1; x >>= 1;`.
- `MUL` has **no immediate** form: `x *= 38;` fails. Use a register, or for a
  0/1 value `m = -m; m &= 38;`.
- Large constants in a `mov` (`t = 0x61707865;`) are fine (MOVW/MOVT).

## Global data

Globals are emitted at the end of the file and read with PC-relative loads
(about ±4 KB). A large export function (fully unrolled code) placed far from the
data gives assembler errors "offset out of range". Read the globals inside a
small local `fn` (local functions are emitted close to the data).

## Barrel shifter

The second operand of ADD/SUB/EOR/AND/ORR/... can be shifted or rotated for free:

```jasmin
a = a + (b >>r 25);   // ADD a, a, b, ror #25
d = a ^ (d >>r 24);   // EOR d, a, d, ror #24
x = y + (z << 2);     // ADD x, y, z, lsl #2
```

Only the second operand. Write `a = c + (b >>r 7)`, not `a = (b >>r 7) + c`.
Avoid `>>r 0` (ROR #0 encodes RRX).

## Cycle costs (Cortex-M4)

| Instruction | Cycles |
|---|---|
| ALU (ADD, EOR, ROR, shifted operand, MOV) | 1 |
| MUL, UMULL, UMLAL, UMAAL | 1 |
| LDR (single) | 2 (back-to-back loads pipeline) |
| STR | 1 |
| LDM/STM of N words | N + 1 |
| branch taken | 2-3 (not taken: 1) |

Flash above ~24 MHz adds wait states; course benchmarks often run at 20-24 MHz.

## Flags

`ADDS/ADCS/SUBS/SBCS` set and use the carry flag. LDR/STR do not touch the
flags, so loads can be placed inside a carry chain. After `SUBS`, C = 1 means
no borrow.

## Calling convention seen from C

- Arguments r0-r3 in order; `reg ptr` arguments become plain pointers in C.
- Mutable `reg ptr` arguments must come **first** in the export signature and be
  returned first in the same order.
- Return value in r0.
