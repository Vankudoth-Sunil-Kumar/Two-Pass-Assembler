<div align="center">

# Two-Pass Assembler & Emulator (SIMPLEX ISA)

**A complete C++ Two-Pass Assembler and Interactive Emulator for the 32-bit SIMPLEX Instruction Set Architecture**

[![Language](https://img.shields.io/badge/Language-C%2B%2B11-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![Architecture](https://img.shields.io/badge/ISA-SIMPLEX%2032--bit-6E40C9?style=for-the-badge)](#simplex-instruction-set-architecture)
[![Course](https://img.shields.io/badge/Course-CS2206%20MiniProject-0E8A16?style=for-the-badge)](#-author)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=for-the-badge)](LICENSE)

</div>

---

## Overview

This project implements a **Two-Pass Assembler** (`asm.cpp`) and an **Interactive Machine Emulator** (`emu.cpp`) for the **SIMPLEX** educational 32-bit accumulator-based architecture.

- **Assembler (`asm.cpp`)**: Translates SIMPLEX assembly source (`.asm`) into 32-bit machine code, resolving forward references, `data` directives, and `SET` constants while generating detailed listing, log, binary object, and hex machine-code files.
- **Emulator (`emu.cpp`)**: Loads assembled `.o` or `.mc` binaries into a 1M-word memory space, executes all 19 SIMPLEX instructions with safety bounds checks, and provides an interactive CLI for inspecting register states, full instruction traces, ISA tables, and memory dumps.

```mermaid
flowchart LR
    A[Source.asm] --> B[Pass 1: Symbol Table & PC]
    B --> C[Pass 2: Resolve & Encode 32-bit Words]
    C -->|Errors| D[Source.log]
    C -->|Success| E[Source.o / Source.mc]
    C -->|Success| F[Source.lst & Source.log]
    E --> G[SIMPLEX Emulator emu]
    G --> H[-run / -before / -after / -trace / -isa / -dump]
```

---

## Features

### Two-Pass Assembler (`asm.cpp`)
- **Pass 1 (Analysis & Symbol Collection)**:
  - Strips `;` comments and trims whitespace.
  - Assigns Program Counter (`PC`) addresses to instructions and `data` directives.
  - Collects label definitions into the symbol table (`labelTable`) and handles `SET` constants without advancing `PC`.
  - Validates label syntax (must begin with a letter, followed by alphanumeric characters) and detects duplicate labels.
- **Pass 2 (Code Generation & Diagnostics)**:
  - Resolves immediate values, label addresses, and PC-relative branch/call offsets.
  - Encodes each instruction into a 32-bit word: `[24-bit signed operand | 8-bit opcode]`.
  - Detects undefined labels, invalid operands, unknown mnemonics, missing operands, and extra tokens.
  - Emits warnings for unused labels and missing `HALT` instructions.
  - Suppresses `.o` generation if any errors are found.
- **Generated Outputs**:
  - `<name>.o` — Binary object file (32-bit little-endian words)
  - `<name>.lst` — Formatted listing (`PC | Machine Word | Mnemonic Operand`)
  - `<name>.log` — Error and warning diagnostic report
  - `<name>.mc` — Hexadecimal machine code text file

### Interactive Emulator (`emu.cpp`)
- **4-Register Architecture**: `A` (accumulator), `B` (secondary register), `SP` (stack pointer), and `PC` (program counter).
- **1M-Word Memory**: `1 << 20` (`1,048,576`) 32-bit words; supports both `.o` (binary) and `.mc` (hex) inputs.
- **Accurate Execution Semantics**: `PC` is incremented before instruction execution; 24-bit operands are sign-extended to 32-bit signed integers.
- **Runtime Protection**:
  - Out-of-bounds `PC` detection
  - Out-of-range memory access detection (`ldl`, `stl`, `ldnl`, `stnl`)
  - Unknown opcode detection
  - Infinite-loop guard (`MAX_STEPS = 100,000`) and terminal trace cap (`MAX_TRACE = 1,000` rows, while saving full traces to file)

---

## SIMPLEX Instruction Set Architecture

### 32-Bit Instruction Format

```text
 31                                     8 7             0
+----------------------------------------+---------------+
|        24-bit Signed Operand           | 8-bit Opcode  |
+----------------------------------------+---------------+
```

### Supported Instructions & Directives

| Opcode | Mnemonic | Operand | Operation | Description |
| :---: | :--- | :---: | :--- | :--- |
| `0` | `ldc` | `value` | `B := A; A := value` | Load constant into `A` |
| `1` | `adc` | `value` | `A := A + value` | Add constant to `A` |
| `2` | `ldl` | `offset` | `B := A; A := mem[SP + offset]` | Load local (SP-relative) |
| `3` | `stl` | `offset` | `mem[SP + offset] := A; A := B` | Store local (SP-relative) |
| `4` | `ldnl` | `offset` | `A := mem[A + offset]` | Load non-local (A-relative) |
| `5` | `stnl` | `offset` | `mem[A + offset] := B` | Store non-local (A-relative) |
| `6` | `add` | — | `A := B + A` | Integer addition |
| `7` | `sub` | — | `A := B - A` | Integer subtraction |
| `8` | `shl` | — | `A := B << A` | Shift left |
| `9` | `shr` | — | `A := B >> A` | Arithmetic shift right |
| `10` | `adj` | `value` | `SP := SP + value` | Adjust stack pointer |
| `11` | `a2sp` | — | `SP := A; A := B` | Transfer `A` to `SP` |
| `12` | `sp2a` | — | `B := A; A := SP` | Transfer `SP` to `A` |
| `13` | `call` | `offset` | `B := A; A := PC; PC := PC + offset` | Call subroutine |
| `14` | `return` | — | `PC := A; A := B` | Return from subroutine |
| `15` | `brz` | `offset` | `if A == 0: PC := PC + offset` | Branch if zero |
| `16` | `brlz` | `offset` | `if A < 0: PC := PC + offset` | Branch if less than zero |
| `17` | `br` | `offset` | `PC := PC + offset` | Unconditional branch |
| `18` | `HALT` | — | Stop execution | Halt the processor |
| — | `data` | `value` | `mem[PC] := value` | Reserve & initialize a 32-bit word |
| — | `SET` | `value` | `label := value` | Assign constant to label (no word emitted) |

---

## Project Structure

```text
Two-Pass-Assembler/
├── asm.cpp                     # Two-pass SIMPLEX assembler source
├── emu.cpp                     # Interactive SIMPLEX emulator source
├── Makefile                    # Cross-platform build & clean rules
├── tests/                      # SIMPLEX assembly test programs (.asm)
│   ├── test01.asm              # Basic instructions, data & forward references
│   ├── test02.asm              # Error detection test suite
│   ├── test03.asm              # SET pseudo-instruction test
│   ├── test04.asm              # Triangle program (47,654 instructions)
│   ├── Sum_of_Array.asm        # Array summation ([10, 20, 30, 40, 50] = 150)
│   ├── min_of_two_nums.asm     # Minimum of two numbers (15, 9 -> 9)
│   ├── memory_access_test.asm  # SP-relative memory & conditional loop test
│   └── BubbleSort.asm          # Bubble sort in SIMPLEX assembly
├── OUTPUTS/                    # Pre-generated assembler & emulator outputs
│   ├── Test01/ ... Test07/     # .asm, .o, .lst, .log, .txt, _trace, _dump, _isa
│   └── BubbleSort/             # BubbleSort outputs & traces
├── 2401CS54_claims.txt         # Feature claims & verification summary
├── 2401CS54_Project_Report.pdf # Detailed project report
├── MiniProjectCS2206.pdf       # Course project specification
├── LICENSE                     # MIT License
└── README.md                   # Project documentation
```

---

## Getting Started

### Prerequisites
- A C++11-compatible compiler (`g++` / MinGW / Clang)
- `make` (optional, for using the `Makefile`)

### Build

Using `make`:
```bash
make
```

Or compile directly with `g++`:
```bash
g++ -std=c++11 -Wall -Wextra -O2 asm.cpp -o asm
g++ -std=c++11 -Wall -Wextra -O2 emu.cpp -o emu
```

> **Windows Note:** Use `asm.exe` / `emu.exe` (or run `make` in MinGW/MSYS2).

### Assemble a Program

```bash
./asm tests/test04.asm
```

This generates `tests/test04.o`, `tests/test04.lst`, `tests/test04.log`, and `tests/test04.mc`.

### Run in the Emulator

```bash
./emu tests/test04.o
```

*(You can also pass a `.mc` file directly: `./emu tests/test04.mc`.)*

---

## Interactive Emulator Commands

Once loaded, the emulator presents an interactive prompt:

| Command | Output File | Description |
| :--- | :--- | :--- |
| `-run` | `<name>.txt` | Simple execution log with final step count and status |
| `-before` | `<name>_before.txt` | Register values (`A`, `B`, `SP`, `PC`) **before** each instruction |
| `-after` | `<name>_after.txt` | Register values (`A`, `B`, `SP`, `PC`) **after** each instruction |
| `-trace` | `<name>_trace.txt` | Full trace table: `BEFORE \| Instruction \| Memory \| AFTER` |
| `-isa` | `<name>_isa.txt` | Formatted SIMPLEX ISA reference table |
| `-dump` | `<name>_dump.txt` | Hexadecimal memory dump of loaded program words |
| `0` | — | Exit the emulator |

---

## Sample Output

### Listing File (`test04.lst`)
```text
00000000 00100000 ldc 0x1000
00000001 0000000B a2sp
00000002 FFFFFF0A adj -1
00000003 00004B00 ldc result
00000004 00000003 stl 0
00000005 00004A00 ldc count
00000006 00000004 ldnl 0
00000007 0000020D call main
00000008 0000010A adj 1
00000009 00000012 HALT
0000000A main:
0000000A FFFFFD0A adj -3
```

### Instruction Trace (`test04_trace.txt`)
```text
--------------------------------------------------------------------------------------------------------------------------------
|                  BEFORE                   |            INSTRUCTION            |                   AFTER                   |
--------------------------------------------------------------------------------------------------------------------------------
| A        | B        | SP       | PC       | No    | Memory   | Mnemonic+Op    | A        | B        | SP       | PC       |
--------------------------------------------------------------------------------------------------------------------------------
|00000000  |00000000  |00000000  |00000000  |      1|00100000  |ldc 0x1000      |00001000  |00000000  |00000000  |00000001  |
|00001000  |00000000  |00000000  |00000001  |      2|0000000B  |a2sp            |00000000  |00000000  |00001000  |00000002  |
|00000000  |00000000  |00001000  |00000002  |      3|FFFFFF0A  |adj 0xFFFFFFFF  |00000000  |00000000  |00000FFF  |00000003  |
```

---

## Test Programs Summary

| Test | Source File | Purpose & Verified Result |
| :--- | :--- | :--- |
| **Test01** | `tests/test01.asm` | Basic `ldc`, `br`, `data`, and forward references |
| **Test02** | `tests/test02.asm` | Error detection suite (duplicate labels, undefined labels, invalid syntax) |
| **Test03** | `tests/test03.asm` | `SET` pseudo-instruction behavior (no machine word emitted) |
| **Test04** | `tests/test04.asm` | Triangle program from specification (`47,654` instructions executed, halts cleanly) |
| **Test05** | `tests/Sum_of_Array.asm` | Sums array `[10, 20, 30, 40, 50]` -> `150` (`0x00000096`) |
| **Test06** | `tests/min_of_two_nums.asm` | Finds minimum of `a = 15` and `b = 9` -> `9` (`0x00000009`) |
| **Test07** | `tests/memory_access_test.asm` | Tests forward references, `stl`/`ldl`, and `brlz` loop (5 iterations) |
| **BubbleSort** | `tests/BubbleSort.asm` | Sorts an integer array in memory using Bubble Sort |

---

## Author

**Vankudoth Sunil Kumar**
- Roll Number: `2401CS54`
- Course: `CS2206` MiniProject
- GitHub: [@Vankudoth-Sunil-Kumar](https://github.com/Vankudoth-Sunil-Kumar)

---

## License

This project is licensed under the [MIT License](LICENSE).
