# Double McHarvard Processor Simulator

A C-based simulator of a fictional 16-bit Double McHarvard processor with Cheese Circular Shifts, developed for the Computer Systems Architecture course (CSEN 601) at the German University in Cairo (GUC).

The simulator reads an assembly program from a text file, encodes instructions into machine code, and simulates processor execution cycle by cycle using a 3-stage pipeline.

## Course Information

| Field | Details |
|---|---|
| University | German University in Cairo (GUC) |
| Course | Computer Systems Architecture (CSEN 601) |
| Semester | Spring 2026 |
| Package | Package 4 – Double McHarvard with Cheese Circular Shifts |
| Team Number | TODO |
| Team Name | TODO |

## Architecture Overview

The simulator implements a fictional 16-bit processor with the following specifications:

| Component | Specification |
|---|---|
| Architecture | Harvard Architecture |
| Instruction Memory | 1024 × 16 bits |
| Data Memory | 2048 × 8 bits |
| General-Purpose Registers | 64 × 8 bits |
| Program Counter | 16 bits |
| Status Register | 8 bits |
| Instruction Size | 16 bits |
| Pipeline | 3 stages: Fetch, Decode, Execute |

## Instruction Set

The processor supports 12 instructions:

| Instruction | Description |
|---|---|
| ADD | Addition |
| SUB | Subtraction |
| MUL | Multiplication |
| LDI | Load immediate |
| BEQZ | Branch if equal to zero |
| AND | Bitwise AND |
| OR | Bitwise OR |
| JR | Jump register |
| SAL | Arithmetic shift left |
| SAR | Arithmetic shift right |
| LB | Load byte from memory |
| SB | Store byte to memory |

Instructions use two formats:

- **R-Format:** Opcode, R1, R2
- **I-Format:** Opcode, R1, Immediate

Immediates are signed 6-bit values, except for shift amounts.

## Pipeline Implementation

The processor uses a 3-stage pipeline:

1. **Fetch (IF):** Fetches the instruction from instruction memory and increments the program counter.
2. **Decode (ID):** Decodes the instruction fields, including the opcode, registers, and immediate value.
3. **Execute (EX):** Performs arithmetic and logical operations, memory access, and register write-back.

### Hazard Handling

The simulator handles two types of pipeline hazards:

- **Data Hazards:** Detects dependencies between instructions and inserts a one-cycle stall when required.
- **Control Hazards:** Handles taken branches and jump instructions by flushing instructions already fetched behind them.

## Status Register

The 8-bit Status Register (SREG) contains five processor flags:

| Flag | Description |
|---|---|
| C | Carry |
| V | Overflow |
| N | Negative |
| S | Sign |
| Z | Zero |

The flags are updated according to the instruction-specific rules.

## Project Structure

```text
CA_project 2/
├── main.c           # Entry point and hardware initialization
├── hardware.h       # Memory and register definitions
├── instructions.h   # Opcode definitions
├── parser.h         # Assembly parsing and instruction encoding
├── decode.h         # Instruction decoding helpers
├── execute.h        # Instruction execution and SREG flags
├── pipeline.h       # Pipeline stages and cycle simulation
└── assembly.txt     # Input assembly program
```

## Technologies Used

- C
- GCC Compiler
- Computer Architecture
- Assembly Language
- Pipelining and Hazard Detection

## Getting Started

### Prerequisites

- GCC compiler
- Terminal or command prompt

### Build

Compile the simulator using:

```bash
gcc main.c -o simulator
```

### Run

On Linux/macOS:

```bash
./simulator
```

On Windows:

```powershell
.\simulator.exe
```

**Note:** Run the executable from the project directory because the simulator reads `assembly.txt` from the current working directory.

## Writing an Assembly Program

Edit `assembly.txt` to provide the instructions to be executed.

Example:

```asm
LDI R1 0
BEQZ R1 2
LDI R2 5
LDI R3 6
LDI R4 9
```

- Each instruction occupies one line.
- Registers range from `R0` to `R63`.
- Blank lines and lines starting with `#` are ignored.
- Instructions are encoded into 16-bit machine words.

## Simulation Output

The simulator displays execution information after every clock cycle, including:

- Instructions in the Fetch, Decode, and Execute stages.
- Pipeline register contents.
- Data hazard and control hazard messages.
- Register updates.
- Program Counter and Status Register values.
- Instruction memory contents.
- Non-zero data memory entries.

## Contributors

Ali Hesham (https://github.com/alihesham10)
Ahmed Hesham(https://github.com/ahmedhesham06)

---

Developed as part of the Computer Systems Architecture course (CSEN 601), Spring 2026, at the German University in Cairo.
