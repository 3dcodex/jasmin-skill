# Jasmin syntax cheat sheet (Jasmin 2025.06)

## Storage classes and types

| Declaration | Meaning |
|---|---|
| `reg u32 a b c;` | values in registers (commas between names also accepted) |
| `stack u32 s;` | a value in the stack frame (used to "spill") |
| `reg u32[16] x;` | register array: only constant indices (e.g. inside `for`); expanded into 16 registers |
| `stack u32[16] st;` | stack array |
| `stack u8[32] t;` | byte array |
| `reg ptr u32[16] p;` | pointer to a fixed-size array; used like the array itself |
| `stack ptr u32[16] p_s;` | a pointer saved on the stack (`p_s = p; ... p = p_s;`) |
| `reg bool cf;` | a flag (carry etc.) |
| `inline int i;` | compile-time integer (loop counters of `for`) |
| `param int N = 32;` | global compile-time constant |
| `u32[N] tbl = { ... };` | global read-only data |

Types: `u8 u16 u32 u64` (and wider on x86). Casts are explicit:
`b = (8u) a;` truncates, `a = (32u) b;` zero-extends.

## Expressions and assignment

```jasmin
a = b;  a += b;  a -= b;  a *= b;      // wrap mod 2^32
a &= b; a |= b;  a ^= b;  a = -a;  a = !a;
a <<= 3; a >>= 3;                       // logical shifts
a >>s= 3;                               // arithmetic shift (signed)
a = a <<r 16;  a = a >>r 7;             // rotations
a = b + (c >>r 25);                     // shifted second operand (ARM barrel shifter)
```

Comparisons in conditions: `==, !=, <, <=, >, >=` (unsigned by default;
`<s` etc. for signed).

## Memory

```jasmin
x = [p + 4];            // 32-bit load at byte address p + 4 (p is reg u32)
[p + 4] = x;            // store
x = [p + 4*i];          // scaled index (i is a register)
t = (32u) [:u8 p + i];  // byte load, zero-extended
[:u8 p + i] = (8u) t;   // byte store
w = a.[:u32 4*k];       // read 4 bytes of a u8 array as u32 (byte offset)
a.[:u32 4*k] = w;       // write
w = (32u) q[:u8 i];     // byte i of a u32 array (q = reg ptr; on a stack array use q = st first)
```

Old forms (`(u8)[e]`, `t[u8 e]`, `t.[u32 e]`) still compile with a deprecation
warning.

## Arrays and sub-arrays

```jasmin
p = st;                    // reg ptr to a stack array
q = st[8:8];               // sub-array: start 8, length 8
r[8:8] = f(r[8:8], a, b);  // pass a slice to a function and write it back
st = #copy(other);         // whole-array copy
```

## Control flow

```jasmin
if (x == 0) { ... } else { ... }
while (i < n) { ...; i += 1; }          // real loop (branch)
for i = 0 to 16 { ... }                 // UNROLLED at compile time, i is inline int
for i = 15 downto 0 { ... }
```

## Functions

| Kind | Behaviour |
|---|---|
| `export fn f(...)` | C ABI entry point, callable from C; at least one per file |
| `fn f(...)` | local function, real call; no fixed ABI; arrays passed as `reg ptr` |
| `inline fn f(...)` | copied into the caller; may take/return `stack` arrays and `inline int` parameters |

```jasmin
fn add(reg ptr u32[8] r, reg ptr u32[8] a b) -> reg ptr u32[8] { ...; return r; }
r = add(r, a, b);                   // the result must be assigned back
a, b = two_results(a, b);           // multiple returns
() = #spill(x, y);  () = #unspill(x, y);   // explicit spill/unspill
```

Array arguments: passing a `stack` array to a `reg ptr` parameter is automatic.
The output array may not be one of the inputs (see errors.md).

## Intrinsics (arm-m4)

```jasmin
n, z, cf, v, x = #ADDS(x, y);        // add, set flags
n, z, cf, v, x = #ADCS(x, y, cf);    // add with carry, set flags
x = #ADC(x, y, cf);                   // add with carry
n, z, cf, v, x = #SUBS(x, y);        // C = 1 means NO borrow
n, z, cf, v, x = #SBCS(x, y, cf);
m = #SBC(zero, zero, cf);             // -borrow
lo, hi = #UMULL(a, b);                // 32x32 -> 64
lo, hi = #UMLAL(lo, hi, a, b);        // hi:lo += a*b
lo, hi = #UMAAL(lo, hi, a, b);        // hi:lo = a*b + lo + hi  (never overflows)
x = #MOV(y);
```

List them all: `jasminc -arch arm-m4 -help-intrinsics`.

## Annotations

- `#[ct = "secret * public -> secret"]` before an export fn: security types for `jasmin-ct` (`->  ()` when nothing is returned).
- `#[spill]` / `#[nospill]` on variables, with `-auto-spill`.
- `#declassify` creates a proof obligation; avoid unless you know why.
- `require "other.jazz"` includes another file.
