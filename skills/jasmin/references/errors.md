# Jasmin error messages and how to fix them

Messages are from jasminc / jasmin-ct 2025.06 with `-arch arm-m4`. Most also
occur on x86-64.

## Parser and typing

| Message (abridged) | Cause | Fix |
|---|---|---|
| `parse error` at a line with `}` or `for` | missing `;`, loop body not inside `{ }`, `=` instead of `to` | every statement ends with `;`; `for i = 0 to n { ... }` |
| `unknown variable x` | typo, or variable declared in another function | declare it at the top of the function |
| `can not implicitly cast u8 into u32` | mixing widths | `(32u) x` zero-extends, `(8u) x` truncates |
| `the variable i is not an inline int` / `for` with a `reg` bound | `for` needs compile-time bounds | use `while` for a runtime count |
| `Instruction only assigns dead variables` (warning) | result never used | use it, or delete the instruction |
| `deprecated syntax` (warning) | old memory/array access forms | `[:u8 p + i]`, `a.[:u32 4*k]`, `s[:u8 i]` |

## Stack allocation / arrays / pointers

| Message | Cause | Fix |
|---|---|---|
| `the ordering of the arguments or the results is not correct. The reg mut ptr must come first` | mutable `reg ptr` parameters must come first and be returned first, in the same order | `export fn f(reg ptr u32[8] r, reg u32 x) -> reg ptr u32[8]` |
| `region associated to variable r is partial` | `r_s = r;` then `r` was written, then `r = r_s;` restores a stale region | after every write through `r` that you want to keep, re-save `r_s = r;` |
| `some writable reg ptr are not disjoint` | output array is also an input: `r = add(r, r, b)` | compute into a temporary, then copy |
| `conflicting variables ... must be merged` | same array passed twice (`mul(r, a, a)`) forces two params into one register | separate function (`sqr`) that calls an `inline fn` body with `(a, a)` |
| `cannot return a stack variable` / reg ptr to stack from export | export functions can only return what was passed in | return the caller's `reg ptr` |
| `variable x is not initialized` (safety or compiler) | reading an array element before any write | initialise the whole array (loop of `= 0`) |

## Register allocation (arm-m4 has 14)

| Message | Cause | Fix |
|---|---|---|
| `no more free register` | more than 14 values live at one point | keep pointers / loop counters in `stack` vars; reload near use; split a function; reorder so fewer values overlap; `#spill`/`#unspill`; `-auto-spill` |
| `register allocation: variable x must be allocated to r?? but conflicts` | a value needed in a fixed register (argument / return) is still live | copy it to another variable earlier |
| A value is wrong only after a call | callee clobbered a register | save it on the stack before the call |

Typical heavy spots: a full 8x8 schoolbook multiplication (16 result words +
operands) and conditional-subtract ("freeze") code. Compute in pieces, write
finished words to the output array immediately.

## asmgen (instruction selection)

| Message | Cause | Fix |
|---|---|---|
| `the address computation is too complex` | `[p + 4*i + c]`, or `st[:u8 i]` on a stack array (sp + const + reg) | walk a pointer (`p += 16`), or `q = st; x = (32u) q[:u8 i];` |
| `invalid immediate` / `not encodable` | constant not an ARM modified immediate (`&= 0x7fffffff`) | load constant into a register, or `x <<= 1; x >>= 1;` |
| `MUL` with immediate rejected | ARM MUL has no immediate | `t = 38; x *= t;`, or for a 0/1 mask `x = -x; x &= 38;` |
| `rotate by 0` / strange RRX | `>>r 0` | do not rotate by 0 |
| shifted first operand not allowed | `(b >>r 7) + c` | swap: `c + (b >>r 7)` |

## Assembler / linker

| Message | Cause | Fix |
|---|---|---|
| `Error: offset out of range` (GNU as) | PC-relative load of a global from a very large export function | read globals inside a small local `fn`; keep big unrolled code in separate functions |
| `undefined reference to f` | export name mismatch with the C header, or `.s` not regenerated | check the name; `make clean` |

## jasmin-ct

| Message | Meaning | Fix |
|---|---|---|
| `x has type secret it needs to be public` at an `if`/`while` | branch on a secret | replace by mask arithmetic (see constant-time.md) |
| same message at a memory access | secret-dependent index or address | scan the whole table with masks, or restructure |
| `missing ct annotation` / everything treated as secret | no `#[ct = ...]` on the export | add `#[ct = "secret * public -> secret"]` matching the arguments |
| failure inside a callee | the callee leaks on the argument you marked secret | fix the callee (e.g. a branching cmov) |

## Safety checker (`-checksafety`)

Reports possible out-of-bounds accesses, uninitialised reads, division by zero.
For array loops with runtime bounds it may need a range hint; prove bounds by
using `for` loops or by masking indices with `& (N-1)`.

## Board / tooling (STM32F4 Discovery setups)

| Symptom | Fix |
|---|---|
| Test hangs at "Testing UART" | USB-UART TX→PA3, RX→PA2, GND→GND; leave VCC unconnected; press RESET |
| `open failed` on `/dev/ttyUSB0`, or OpenOCD "Cannot enable... USB cable" | device not passed through to the VM: re-select it in VirtualBox Devices→USB |
| VirtualBox "NtCreateFile(\Device\VBoxDrvStub) failed" on Windows | admin PowerShell: `sc.exe start vboxsup`, `sc.exe config vboxsup start= system` (same for `vboxusbmon` if USB is empty) |
| `ERR Unknown command` from the board | press RESET and retry |
| commands lost after `nix develop` | run `nix develop` alone, then the other commands |
