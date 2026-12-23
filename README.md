# OPUS-0

**A C++20 architectural simulator for the RISC-V RV32I base ISA.**

OPUS-0 is a software implementation of the RV32I instruction set,
designed to model architectural state transitions and instruction
execution precisely.

## Project Scope

- RV32I base integer instruction set (40 unique instructions).
- 32-bit architectural registers and program counter.
- Byte-addressable, little-endian memory.
- Instruction fetch, decoding, execution, and state commitment.
- Architectural traps and execution tracing.
- Strict instruction encoding validation.

## Execution Environment

- Single-hart execution.
- Synchronous, in-order instruction execution.
- Naturally aligned data accesses.
- Misaligned data accesses raise corresponding traps.
- FENCE is treated as a no-op.
- No privileged architecture, CSR support, or operating-system interface.

## Out of Scope

- Compressed instructions (RVC).
- Floating-point and multiplication/division extensions.
- Atomic instructions.
- Privileged modes and CSR instructions.
- Pipelining, caches, branch prediction, and speculative execution.
- Multi-hart memory consistency modeling.

## Technology Stack

- C++20
- Clang
- CMake
- Ninja

## Build

```bash
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++
cmake --build build
./build/opus0
