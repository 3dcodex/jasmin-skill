# Testing and measuring Jasmin code

## Commands

```sh
jasminc -arch arm-m4 -o f.s f.jazz            # compile
jasminc -arch arm-m4 -checksafety f.jazz      # safety checker (bounds, init)
jasmin-ct --arch arm-m4 f.jazz                # constant-time checker
jasminc -arch arm-m4 -help-intrinsics         # list intrinsics
```

Typical course Makefiles (pqm4-style, STM32F4 Discovery):

```sh
make test-qemu                                 # run tests in qemu-system-arm
make PLATFORM=stm32f4discovery SERIAL_PORT=/dev/ttyUSB0 test-board
make PLATFORM=stm32f4discovery SERIAL_PORT=/dev/ttyUSB0 bench-board
```

## Testing without a board: qemu-arm user mode

Compile the generated `.s` with a Linux Thumb toolchain and a C test harness,
then run it in user-mode QEMU:

```sh
jasminc -arch arm-m4 -o f.s f.jazz
arm-linux-gnueabihf-gcc -mthumb -static -O1 test.c f.s -o test
qemu-arm ./test
```

`test.c` declares the export functions with their C prototypes
(`reg ptr` → pointer, `reg u32` → `uint32_t`) and compares with a reference
implementation (or with Python-generated vectors). Random testing of field
arithmetic against Python big integers catches carry bugs quickly: generate
thousands of random inputs, including edge values (0, 1, p-1, p, 2^255-1,
2^256-1).

Packages (Debian/Ubuntu): `gcc-arm-linux-gnueabihf qemu-user`; for
bare-metal: `gcc-arm-none-eabi qemu-system-arm`.

## Estimating cycles without a board

Count executed instructions per translation block:

```sh
qemu-arm -one-insn-per-tb -d exec,nochain -D trace.log ./bench
grep -c Trace trace.log
```

Instruction count is a lower bound; on the M4 most ALU/MUL instructions are one
cycle, loads two, taken branches two to three. Expect real cycles ≈ 1.0-1.3 ×
instructions for arithmetic-heavy code. Always confirm on the board when limits
matter.

## Building jasminc without Nix

The release tarball (`jasmin-compiler-vXXXX.tar.bz2`) builds with opam
(OCaml + dune). If the optional safety-checker library (apron) is unavailable,
the compiler itself still builds after stubbing out the safety-checker hook in
`src/main_compiler.ml`; `jasmin-ct` builds from the same tree.

## Debug tips

- Write a tiny export wrapper around a single local function and test it alone.
- Compare intermediate values with a Python model limb by limb.
- If a result is correct in QEMU but wrong on the board: check alignment
  (LDRD/LDM), stack size, and that you rebuilt for the right PLATFORM.
- Keep a lab log: every command, every error, every fix. It pays off for
  reports and oral exams.
