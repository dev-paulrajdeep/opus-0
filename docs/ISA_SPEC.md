# OPUS-0: RV32I Architectural Specification

**Status:** Frozen Specification — v1.0  
**Reference Base:** RISC-V Unprivileged ISA Specification, RV32I Base Integer Instruction Set (v2.1; `Zifencei` and `Zicsr` excluded from base)

## 1. Architectural Profile

| Property | OPUS-0 policy |
| --- | --- |
| Base ISA | RV32I |
| XLEN | 32 bits |
| Registers | x0–x31, all 32 bits |
| PC | 32 bits |
| Instruction alignment | IALIGN=32; instructions and taken branch/jump targets require 4-byte alignment |
| Compressed instructions | Unsupported; RVC encodings (`word[1:0] != 11`) are illegal |
| Harts | One |
| Memory | Byte-addressable, little-endian, configured bounded range |
| Endianness | Little-endian |
| Arithmetic | 32-bit modulo $2^{32}$ arithmetic; no arithmetic overflow traps |
| Instruction count | 40 unique RV32I base instructions |
| Privilege / CSRs | None; no privileged modes, CSRs, or trap vectors |

### 1.1 Register Rules

- `x0` is hardwired to zero. Reads return `0x00000000`; writes are discarded.
- A write to `x0` remains a valid instruction and must still perform loads, stores, branches, jumps, alignment checks, and access validation required by that instruction.
- The PC advances by 4 for a normally completed instruction unless the instruction explicitly selects a taken branch or jump target.
- Sequential PC arithmetic is modulo $2^{32}$: `next_pc = (pc + 4) mod 2^32`.
- Branch and `JAL` targets are computed with modulo-$2^{32}$ PC arithmetic: `target = (pc + sext(offset)) mod 2^32`.
- `JALR` targets are computed as `((x[rs1] + sext(imm12)) mod 2^32) & ~1` (clearing bit 0 after 32-bit addition and wraparound, before alignment validation).
- A 32-bit PC calculation never produces an arithmetic fault or a wider-than-32-bit result.
- PC and register values are 32-bit bit patterns. Unsigned operations interpret them as integers in `0..2^32-1`; signed operations interpret them as two's-complement integers in `-2^31..2^31-1`.
- Addition and subtraction wrap modulo $2^{32}$ with no overflow or underflow trap.

### 1.2 Supported Instruction Set

| Category | Count | Instructions |
| --- | --- | --- |
| Upper immediate | 2 | LUI, AUIPC |
| Immediate arithmetic | 9 | ADDI, SLTI, SLTIU, XORI, ORI, ANDI, SLLI, SRLI, SRAI |
| Register arithmetic | 10 | ADD, SUB, SLL, SLT, SLTU, XOR, SRL, SRA, OR, AND |
| Loads | 5 | LB, LH, LW, LBU, LHU |
| Stores | 3 | SB, SH, SW |
| Branches | 6 | BEQ, BNE, BLT, BGE, BLTU, BGEU |
| Jumps | 2 | JAL, JALR |
| Memory ordering | 1 | FENCE |
| Environment | 2 | ECALL, EBREAK |
| **Total** | **40** | |

Unsupported extensions include RVC (C), M, A, F, D, Zicsr, Zifencei, Zihintpause (as a distinct extension), Ztso, and privileged architecture instructions.

- `Zifencei` (`FENCE.I`) is not implemented and raises `IllegalInstruction`.
- `Ztso` is not implemented as a memory consistency model.
- `FENCE.TSO` (`0x8330000f`) is accepted only as a narrow compatibility encoding and executes as a no-op under OPUS-0's single-hart policy.
- `PAUSE` (`0x0100000f`) falls under the accepted `FENCE` no-op encoding rules and is not treated as a separate extension.
- Unsupported instructions and malformed encodings raise `IllegalInstruction`.

### 1.3 Reset State

- The PC is initialized to an implementation-defined, configured reset address.
- The reset PC must satisfy IALIGN=32 and be 4-byte aligned before execution begins.
- The CPU owns architectural reset state.
- Program loading and initial-state injection are host-runner responsibilities.
- Program loading must not modify `x0` (reads of `x0` always return `0x00000000`).
- The host runner must establish a valid initial PC before execution.
- `x0` is zero.
- The general-purpose registers `x1`–`x31` are initialized to zero unless the host runner explicitly injects initial state.
- Memory contents begin according to the configured memory model or loaded program image.
- The retired-instruction counter (`instret`, a 64-bit unsigned simulator counter) begins at zero.
- The machine begins in a normal running state, not `HALTED_BREAKPOINT`.

## 2. Execution Environment

OPUS-0 is a single-hart, synchronous, in-order architectural simulator. It models no caches, speculation, branch prediction, memory-mapped devices, concurrent harts, or externally visible memory ordering.

### 2.1 Memory Model

- Memory is byte-addressable and uses 32-bit addresses.
- Memory is little-endian.
- The valid memory range is defined by the configured memory model.
- Loads and stores are completed synchronously and in program order.
- Because there are no caches or pipelines, a committed store to an instruction address is immediately visible to subsequent instruction fetches without `FENCE.I`.
- An effective address is calculated as `(x[rs1] + sext(imm12)) mod 2^32`.
- Address calculations wrap modulo $2^{32}$ before alignment and range validation.
- A memory access is valid only if every byte in its access width lies within the configured memory range.
- An access span must not cross the $2^{32}$ address boundary; the final byte is `addr + width - 1` and must remain within 32-bit address space. (Naturally aligned RV32I accesses satisfy this automatically, because the highest aligned addresses are `0xFFFFFFFF` for byte, `0xFFFFFFFE` for halfword, and `0xFFFFFFFC` for word; implementations must still avoid 32-bit overflow when computing the exclusive end address `addr + width`.)
- `LB`/`LBU`/`SB` access exactly one byte.
- `LH`/`LHU`/`SH` access exactly two consecutive bytes.
- `LW`/`SW` access exactly four consecutive bytes.
- Multi-byte accesses use little-endian byte ordering (least significant byte at the lowest address).
- A store must validate alignment and its complete access range before modifying any memory byte.
- Alignment validation takes precedence over memory-range validation when both conditions fail.

| Access | Alignment | Instructions |
| --- | --- | --- |
| Byte | Any address (`addr % 1 == 0`) | LB, LBU, SB |
| Halfword | Address divisible by 2 (`addr % 2 == 0`) | LH, LHU, SH |
| Word | Address divisible by 4 (`addr % 4 == 0`) | LW, SW |

Misaligned loads raise `LoadAddressMisaligned`. Misaligned stores raise `StoreAddressMisaligned`. Aligned (or byte) accesses with any byte outside the configured memory range raise `LoadAccessFault` or `StoreAccessFault`.

`LB` and `LH` sign-extend their loaded values to 32 bits. `LBU` and `LHU` zero-extend them to 32 bits. `LW` loads all 32 bits. `SB` writes bits `7:0`, `SH` writes bits `15:0`, and `SW` writes all 32 bits of `x[rs2]`.

### 2.2 FENCE

- `FENCE` is identified when opcode `0001111` and `funct3` `000` both match.
- `FENCE` is a valid RV32I base instruction.
- `FENCE` executes as a no-op in the OPUS-0 single-hart execution environment.
- Successful execution advances the PC by 4 (`next_pc = (pc + 4) mod 2^32`).
- `rs1` and `rd` are ignored by both decode and execution (consistent with RV32I forward-compatibility rules for finer-grain fences and `HINT`s).
- A standard `FENCE` has `fm=0000`, and `pred`/`succ` select the requested ordering; those fields do not change OPUS-0 behavior.
- `FENCE.TSO` is the specific encoding `0x8330000f` (`fm=1000`, `pred=RW`, `succ=RW`, `rs1=0`, `funct3=000`, `rd=0`, `opcode=0001111`); it is recognized for compatibility and executes as a no-op.
- Other reserved `fm`, `pred`, and `succ` combinations with opcode `0001111` and `funct3=000` are treated as normal `FENCE` no-ops, not as `IllegalInstruction`.
- `FENCE.TSO` is not an additional instruction and is not counted as a 41st RV32I instruction.
- `MISC-MEM` encodings with any `funct3` other than `000` (including `FENCE.I`, `funct3=001`) raise `IllegalInstruction`.

The no-op behavior is sufficient because OPUS-0 is single-hart, synchronous, and in-order. No additional memory-ordering state is required.

### 2.3 Environment Instructions

`ECALL` is valid and reports `EnvironmentCall`. OPUS-0 implements no privilege modes, trap vectors, or CSRs, so the host runner decides whether execution terminates or continues through an external mechanism.

`EBREAK` is valid and reports `Breakpoint`. OPUS-0 uses the simulator-specific halted breakpoint convention described in Section 8.

## 3. Execution Order and Atomicity

Every instruction conceptually follows:

`FETCH -> DECODE -> COMPUTE -> VALIDATE -> COMMIT`

### 3.1 FETCH

- Read the 32-bit little-endian instruction word from the 4 bytes `pc..pc+3`.
- Instruction fetch requires a 4-byte-aligned PC (`pc % 4 == 0`).
- The configured reset PC must satisfy IALIGN=32 before execution begins.
- Taken branches and jumps validate their target alignment before commit.
- A misaligned target raises `InstructionAddressMisaligned` at the branch or jump instruction that attempted the transfer.
- If any byte in `pc..pc+3` is inaccessible or outside the configured memory range, `InstructionAccessFault` is raised with `trap_value = pc`.
- An unaligned PC introduced through external state modification is an invalid simulator state, not an ordinary fetch fault.
- No instruction is decoded or retired when fetch fails.
- Instruction-fetch faults occur before decoding.

### 3.2 DECODE

- Match the instruction opcode and relevant `funct3`, `funct7`, and reserved fields.
- Extract `rs1`, `rs2`, `rd`, and the instruction-specific immediate.
- Validate reserved fields and compatibility encodings.
- Decode faults (`IllegalInstruction`) take precedence over execute-time faults.

### 3.3 COMPUTE

- Read all source operands (`x[rs1]`, `x[rs2]`) and `pc` without changing architectural state. (For instructions where `rd == rs1` or `rd == rs2`, including `JALR`, the source value read here is the pre-instruction value.)
- Calculate candidate register or memory results.
- Calculate effective addresses and candidate next-PC values using modulo-$2^{32}$ arithmetic.
- Prepare pending writes for commit.

### 3.4 VALIDATE

- Validate `ECALL` / `EBREAK` exact-encoding environment outcomes.
- Validate taken branch or jump target alignment (`target % 4 == 0`).
- Validate data-load or store alignment before range checking.
- Validate that the complete load or store access span lies within the configured memory range.
- Determine whether the instruction retires, traps, or enters `HALTED_BREAKPOINT`.

End-to-end fault and trap precedence for a single instruction step:

1. `InstructionAccessFault` (FETCH: any byte of `pc..pc+3` outside configured memory or inaccessible)
2. `IllegalInstruction` (DECODE: `word[1:0] != 11`, unknown opcode, invalid `funct3`/`funct7`, or invalid reserved field)
3. `EnvironmentCall` / `Breakpoint` (valid exact `ECALL` or `EBREAK` encoding)
4. `InstructionAddressMisaligned` (VALIDATE: taken branch, `JAL`, or masked `JALR` target has `target % 4 != 0`)
5. `LoadAddressMisaligned` / `StoreAddressMisaligned` (VALIDATE: data effective address violates natural alignment)
6. `LoadAccessFault` / `StoreAccessFault` (VALIDATE: any byte of the aligned or byte data access lies outside configured memory)

### 3.5 COMMIT

- Apply pending register writes (discarding writes to `x0`).
- Apply pending memory writes.
- Update the PC using modulo-$2^{32}$ arithmetic.
- Increment the retired-instruction counter (`instret`).

An instruction produces exactly one of these outcomes:

- **Retired:** all computation and validation succeed, architectural updates commit, PC advances or transfers, and retirement increments.
- **Trapped:** an architectural exception or environment call is reported, no architectural state is changed, PC remains at the faulting instruction, and retirement does not increment.
- **Halted:** the simulator enters a terminal status such as `HALTED_BREAKPOINT`; PC and architectural state remain as specified by the halt convention, and retirement does not increment.

For `ECALL`, distinguish the environment-call event from an ordinary implementation failure:

- `EnvironmentCall` is reported as a distinct trap outcome.
- OPUS-0 does not perform privileged trap entry or modify privileged state.
- The host runner may inspect the environment-call event and decide whether execution should terminate or continue through an external mechanism.

If an instruction faults before commit:

- No destination register is changed.
- No memory location is changed.
- The PC remains at the faulting instruction.
- The instruction is not retired.
- A fault record is produced:

`{ cause, pc, trap_value }`

## 4. Decoding and Invalid Encodings

A valid 32-bit instruction must match the RV32I encoding and all reserved-field constraints required by OPUS-0. Unsupported extension instructions raise `IllegalInstruction`. Reserved encodings raise `IllegalInstruction` except for the explicitly accepted `FENCE` compatibility rules in Sections 2.2 and 4.2.

### 4.1 Opcode Map and Strict Encoding Rules

Valid 7-bit opcodes (`inst[6:0]`):

| Opcode | Group | Format | Valid encodings |
| --- | --- | --- | --- |
| `0110111` | `LUI` | U | All `imm[31:12]`, `rd` |
| `0010111` | `AUIPC` | U | All `imm[31:12]`, `rd` |
| `1101111` | `JAL` | J | All `imm`, `rd` |
| `1100111` | `JALR` | I | `funct3 = 000` only |
| `1100011` | `BRANCH` | B | `funct3` in `{000, 001, 100, 101, 110, 111}` |
| `0000011` | `LOAD` | I | `funct3` in `{000, 001, 010, 100, 101}` |
| `0100011` | `STORE` | S | `funct3` in `{000, 001, 010}` |
| `0010011` | `OP-IMM` | I | `funct3` in `{000, 010, 011, 100, 110, 111}`; `001` with `inst[31:25]=0000000`; `101` with `inst[31:25]` in `{0000000, 0100000}` |
| `0110011` | `OP` | R | `funct7=0000000` with any `funct3`; `funct7=0100000` with `funct3` in `{000, 101}` |
| `0001111` | `MISC-MEM` | I | `funct3 = 000` only (`FENCE` / `FENCE.TSO` compatibility) |
| `1110011` | `SYSTEM` | I | Exact `0x00000073` (`ECALL`) and `0x00100073` (`EBREAK`) only |

Strict rules:

- Any opcode not listed above raises `IllegalInstruction`.
- Any invalid `funct3`, `funct7`, or reserved field raises `IllegalInstruction`.
- Instructions with `word[1:0] != 11` are illegal because RVC is unsupported.
- `0x00000000` and `0xFFFFFFFF` are illegal.
- `rd=x0` is always valid and is never an encoding fault.
- An instruction targeting `x0` must still perform loads, stores, control-flow checks, and exception validation.

### 4.2 SYSTEM and MISC-MEM

- `ECALL` is valid only as exact encoding `0x00000073`.
- `EBREAK` is valid only as exact encoding `0x00100073`.
- All other `SYSTEM` encodings (opcode `1110011`), including CSR instructions (`Zicsr`) and privilege instructions (`MRET`, `SRET`, `WFI`, `SFENCE.VMA`, etc.), raise `IllegalInstruction`.
- `FENCE` is valid for opcode `0001111` with `funct3 = 000`, regardless of `rs1` or `rd`.
- Decode validates opcode `0001111` and `funct3 = 000` before interpreting `FENCE` fields.
- `FENCE` fields `fm`, `pred`, and `succ` are not decoded as `IllegalInstruction` selectors.
- `fm=0000` is a normal `FENCE`; exact encoding `0x8330000f` (`fm=1000`, `pred=RW`, `succ=RW`, `rs1=0`, `rd=0`) is `FENCE.TSO`.
- Other reserved `FENCE` field configurations with opcode `0001111` and `funct3=000` are treated as normal fences.
- `FENCE.TSO` is not a separate extension or 41st instruction.
- `MISC-MEM` with any `funct3` other than `000` (including `FENCE.I`, `funct3=001`) raises `IllegalInstruction`.

### 4.3 IllegalInstruction

For an illegal instruction:

- `cause = IllegalInstruction`
- `trap_value = complete 32-bit instruction word` (as fetched from `pc`)
- `pc = address of the faulting instruction`
- No architectural state is changed
- The instruction is not retired

## 5. Instruction Reference

Unless otherwise stated, `pc` means the address of the executing instruction, `sext(n)` means sign-extension from the most significant bit of `n` to 32 bits, `unsigned(v)` interprets a 32-bit value in `0..2^32-1`, `signed(v)` interprets it as two's-complement in `-2^31..2^31-1`, and all addition/subtraction wraps modulo $2^{32}$. Every non-branch, non-jump, non-trapping instruction advances `pc = (pc + 4) mod 2^32`.

### 5.0 Encoding Formats and Immediate Reconstruction

| Format | Bit layout |
| --- | --- |
| R | `funct7[31:25] rs2[24:20] rs1[19:15] funct3[14:12] rd[11:7] opcode[6:0]` |
| I | `imm[11:0][31:20] rs1[19:15] funct3[14:12] rd[11:7] opcode[6:0]` |
| S | `imm[11:5][31:25] rs2[24:20] rs1[19:15] funct3[14:12] imm[4:0][11:7] opcode[6:0]` |
| B | `imm[12][31] imm[10:5][30:25] rs2[24:20] rs1[19:15] funct3[14:12] imm[4:1][11:8] imm[11][7] opcode[6:0]` |
| U | `imm[31:12][31:12] rd[11:7] opcode[6:0]` |
| J | `imm[20][31] imm[10:1][30:21] imm[11][20] imm[19:12][19:12] rd[11:7] opcode[6:0]` |

Immediate reconstruction rules (in every signed format, `inst[31]` is the sign bit):

- **I-type:** `imm = sext(inst[31:20])` — range `-2048..2047`.
- **S-type:** `imm = sext({inst[31:25], inst[11:7]})` — range `-2048..2047`.
- **B-type:** `offset = sext({inst[31], inst[7], inst[30:25], inst[11:8], 0})` — range `-4096..4094`, step 2.
- **U-type:** `upper = {inst[31:12], 12'b0}` (equivalently `inst[31:12] << 12`) — bits `11:0` are zero.
- **J-type:** `offset = sext({inst[31], inst[19:12], inst[20], inst[30:21], 0})` — range `-1048576..1048574`, step 2.

Bit 0 of B-type and J-type offsets is always zero.

### 5.1 Upper Immediate

#### LUI

- Format: U
- Encoding: `imm[31:12] rd 0110111`
- Syntax: `lui rd, imm20`
- Operation: `x[rd] = {inst[31:12], 12'b0}`
- PC: `pc = (pc + 4) mod 2^32`
- Faults: None

The 20-bit field `inst[31:12]` is placed in bits `31:12`; bits `11:0` are zero.

#### AUIPC

- Format: U
- Encoding: `imm[31:12] rd 0010111`
- Syntax: `auipc rd, imm20`
- Operation: `x[rd] = (pc + {inst[31:12], 12'b0}) mod 2^32`
- PC: `pc = (pc + 4) mod 2^32`
- Faults: None

### 5.2 Immediate Arithmetic

For I-type arithmetic instructions (opcode `0010011`):

- Encoding: `imm[11:0] rs1 funct3 rd 0010011`
- `imm12 = inst[31:20]`; sign-extended immediate is `sext(imm12)`.
- Shift instructions extract `shamt = inst[24:20]` (`0..31`) and require `inst[31:25] == 0000000` for `SLLI`/`SRLI` and `inst[31:25] == 0100000` for `SRAI`. Any other `inst[31:25]` value for `funct3=001` or `funct3=101` raises `IllegalInstruction`.

#### ADDI

- Encoding: `imm[11:0] rs1 000 rd 0010011`
- Operation: `x[rd] = (x[rs1] + sext(imm12)) mod 2^32`
- Example: `addi x1, x0, 5`

#### SLTI

- Encoding: `imm[11:0] rs1 010 rd 0010011`
- Operation: `x[rd] = (signed(x[rs1]) < signed(sext(imm12))) ? 1 : 0`

#### SLTIU

- Encoding: `imm[11:0] rs1 011 rd 0010011`
- Operation: `x[rd] = (unsigned(x[rs1]) < unsigned(sext(imm12))) ? 1 : 0`
- Note: `imm12` is first sign-extended to 32 bits, then interpreted as unsigned (so `imm12 = 1` tests `x[rs1] == 0`, and `imm12 = -1` compares against `0xFFFFFFFF`).

#### XORI

- Encoding: `imm[11:0] rs1 100 rd 0010011`
- Operation: `x[rd] = x[rs1] XOR sext(imm12)`

#### ORI

- Encoding: `imm[11:0] rs1 110 rd 0010011`
- Operation: `x[rd] = x[rs1] OR sext(imm12)`

#### ANDI

- Encoding: `imm[11:0] rs1 111 rd 0010011`
- Operation: `x[rd] = x[rs1] AND sext(imm12)`

#### SLLI

- Encoding: `0000000 shamt rs1 001 rd 0010011`
- Operation: `x[rd] = (x[rs1] << shamt) mod 2^32` (zeros shifted into least significant bits)
- Constraint: `shamt` is in `0..31`; `inst[31:25] == 0000000`.

#### SRLI

- Encoding: `0000000 shamt rs1 101 rd 0010011`
- Operation: `x[rd] = unsigned(x[rs1]) >> shamt` (logical right shift; zeros shifted into most significant bits)
- Constraint: `shamt` is in `0..31`; `inst[31:25] == 0000000`.

#### SRAI

- Encoding: `0100000 shamt rs1 101 rd 0010011`
- Operation: `x[rd] = signed(x[rs1]) >> shamt` (arithmetic right shift; sign bit `x[rs1][31]` replicated into most significant bits)
- Constraint: `shamt` is in `0..31`; `inst[31:25] == 0100000`.

All immediate arithmetic instructions advance `pc = (pc + 4) mod 2^32` and trap only through decode if malformed. No arithmetic overflow trap is raised.

### 5.3 Register Arithmetic

All R-type instructions (opcode `0110011`) use:

`funct7 rs2 rs1 funct3 rd 0110011`

#### ADD

- Encoding: `0000000 rs2 rs1 000 rd 0110011`
- Operation: `x[rd] = (x[rs1] + x[rs2]) mod 2^32`

#### SUB

- Encoding: `0100000 rs2 rs1 000 rd 0110011`
- Operation: `x[rd] = (x[rs1] - x[rs2]) mod 2^32`

#### SLL

- Encoding: `0000000 rs2 rs1 001 rd 0110011`
- Operation: `x[rd] = (x[rs1] << (x[rs2] & 31)) mod 2^32` (zeros shifted into least significant bits; upper 27 bits of `x[rs2]` ignored)

#### SLT

- Encoding: `0000000 rs2 rs1 010 rd 0110011`
- Operation: `x[rd] = (signed(x[rs1]) < signed(x[rs2])) ? 1 : 0`

#### SLTU

- Encoding: `0000000 rs2 rs1 011 rd 0110011`
- Operation: `x[rd] = (unsigned(x[rs1]) < unsigned(x[rs2])) ? 1 : 0`

#### XOR

- Encoding: `0000000 rs2 rs1 100 rd 0110011`
- Operation: `x[rd] = x[rs1] XOR x[rs2]`

#### SRL

- Encoding: `0000000 rs2 rs1 101 rd 0110011`
- Operation: `x[rd] = unsigned(x[rs1]) >> (x[rs2] & 31)` (logical right shift; zeros shifted into most significant bits; upper 27 bits of `x[rs2]` ignored)

#### SRA

- Encoding: `0100000 rs2 rs1 101 rd 0110011`
- Operation: `x[rd] = signed(x[rs1]) >> (x[rs2] & 31)` (arithmetic right shift; sign bit `x[rs1][31]` replicated into most significant bits; upper 27 bits of `x[rs2]` ignored)

#### OR

- Encoding: `0000000 rs2 rs1 110 rd 0110011`
- Operation: `x[rd] = x[rs1] OR x[rs2]`

#### AND

- Encoding: `0000000 rs2 rs1 111 rd 0110011`
- Operation: `x[rd] = x[rs1] AND x[rs2]`

All register arithmetic instructions advance `pc = (pc + 4) mod 2^32`. Any `funct7` value other than the single valid value listed for each instruction (including `0100000` with `funct3` other than `000` or `101`) raises `IllegalInstruction`. No arithmetic overflow trap is raised.

### 5.4 Loads

Load encoding (opcode `0000011`):

`imm[11:0] rs1 funct3 rd 0000011`

The effective address is `eff_addr = (x[rs1] + sext(imm12)) mod 2^32`.

| Instruction | `funct3` | Size | Extension | Little-endian value |
| --- | --- | --- | --- | --- |
| LB | `000` | 1 byte | Sign | `sext(mem[eff_addr])` |
| LH | `001` | 2 bytes | Sign | `sext(mem[eff_addr] \| (mem[eff_addr+1] << 8))` |
| LW | `010` | 4 bytes | None | `mem[eff_addr] \| (mem[eff_addr+1] << 8) \| (mem[eff_addr+2] << 16) \| (mem[eff_addr+3] << 24)` |
| LBU | `100` | 1 byte | Zero | `zext(mem[eff_addr])` |
| LHU | `101` | 2 bytes | Zero | `zext(mem[eff_addr] \| (mem[eff_addr+1] << 8))` |

- `funct3` values `011`, `110`, and `111` raise `IllegalInstruction`.
- `LB`/`LBU` access 1 byte at `eff_addr`; no alignment check is required.
- `LH`/`LHU` access 2 consecutive bytes and require `eff_addr % 2 == 0`.
- `LW` accesses 4 consecutive bytes and requires `eff_addr % 4 == 0`.
- Alignment is checked before range validation; misalignment raises `LoadAddressMisaligned`.
- If alignment is valid, every accessed byte must be in the configured memory range or the load raises `LoadAccessFault`.
- A load to `x0` still validates alignment and memory bounds and may fault.
- On a load fault, `rd` and `pc` remain unchanged and the instruction is not retired.
- Successful loads write `rd` (unless `rd == x0`) and advance `pc = (pc + 4) mod 2^32`.

### 5.5 Stores

Store encoding (opcode `0100011`):

`imm[11:5] rs2 rs1 funct3 imm[4:0] 0100011`

The effective address is `eff_addr = (x[rs1] + sext({imm[11:5], imm[4:0]})) mod 2^32`.

| Instruction | `funct3` | Size | Written bits & byte order |
| --- | --- | --- | --- |
| SB | `000` | 1 byte | `mem[eff_addr] = x[rs2][7:0]` |
| SH | `001` | 2 bytes | `mem[eff_addr] = x[rs2][7:0]`, `mem[eff_addr+1] = x[rs2][15:8]` |
| SW | `010` | 4 bytes | `mem[eff_addr+i] = x[rs2][8*i+7 : 8*i]` for `i = 0..3` |

- `funct3` values `011`, `100`, `101`, `110`, and `111` raise `IllegalInstruction`.
- `SB` accesses 1 byte at `eff_addr`; no alignment check is required.
- `SH` accesses 2 consecutive bytes and requires `eff_addr % 2 == 0`.
- `SW` accesses 4 consecutive bytes and requires `eff_addr % 4 == 0`.
- Alignment is checked before range validation; misalignment raises `StoreAddressMisaligned`.
- The complete store span must be valid within the configured memory range before the first memory byte is modified; otherwise `StoreAccessFault` is raised.
- On a store fault, memory and `pc` remain unchanged and the instruction is not retired.
- Successful stores advance `pc = (pc + 4) mod 2^32`.

### 5.6 Conditional Branches

All branches use B-type encoding (opcode `1100011`):

`imm[12|10:5] rs2 rs1 funct3 imm[4:1|11] 1100011`

The 13-bit offset has bit 0 implicitly zero, is sign-extended to 32 bits, and has range `-4096..4094` in steps of 2 bytes.

| Instruction | `funct3` | Comparison | Taken condition |
| --- | --- | --- | --- |
| BEQ | `000` | Equality | `x[rs1] == x[rs2]` |
| BNE | `001` | Equality | `x[rs1] != x[rs2]` |
| BLT | `100` | Signed | `signed(x[rs1]) < signed(x[rs2])` |
| BGE | `101` | Signed | `signed(x[rs1]) >= signed(x[rs2])` |
| BLTU | `110` | Unsigned | `unsigned(x[rs1]) < unsigned(x[rs2])` |
| BGEU | `111` | Unsigned | `unsigned(x[rs1]) >= unsigned(x[rs2])` |

- `funct3` values `010` and `011` raise `IllegalInstruction`.
- A taken branch computes `target = (pc + sext(offset13)) mod 2^32`.
- A not-taken branch sets `pc = (pc + 4) mod 2^32` and never raises `InstructionAddressMisaligned`.
- A taken branch with `target % 4 != 0` raises `InstructionAddressMisaligned` with `trap_value = target`.
- On a fault, `pc` remains unchanged and the instruction is not retired.

### 5.7 Jumps

#### JAL

- Format: J
- Encoding: `imm[20|10:1|11|19:12] rd 1101111`
- Syntax: `jal rd, offset`
- Offset range: `-1048576..1048574` in steps of 2 bytes (bit 0 is implicitly zero).
- Operation:
  - `return_address = (pc + 4) mod 2^32`
  - `target = (pc + sext(offset21)) mod 2^32`
- The target must satisfy `target % 4 == 0`.
- An unaligned target raises `InstructionAddressMisaligned` with `trap_value = target` and discards the link-register write.
- On success, `pc = target` and `x[rd] = return_address` (unless `rd == x0`).

#### JALR

- Format: I
- Encoding: `imm[11:0] rs1 000 rd 1100111`
- Syntax: `jalr rd, imm(rs1)`
- Operation:
  - `return_address = (pc + 4) mod 2^32`
  - `target = ((x[rs1] + sext(imm12)) mod 2^32) & ~1`
- The source register `x[rs1]` is read before writing `x[rd]`, so `rd == rs1` uses the pre-instruction value of `x[rs1]` to compute `target`.
- Bit 0 is cleared *after* the 32-bit addition/wraparound and *before* the 4-byte alignment check (so e.g. `0x1001` becomes `0x1000` and succeeds, while `0x1002` and `0x1003` both become `0x1002` and fault with `trap_value = 0x1002`).
- An unaligned target raises `InstructionAddressMisaligned` with `trap_value = target` and discards the link-register write.
- On success, `pc = target` and `x[rd] = return_address` (unless `rd == x0`).
- `JALR` with any `funct3` other than `000` raises `IllegalInstruction`.

### 5.8 Memory Ordering

#### FENCE

- Encoding: `fm[31:28] pred[27:24] succ[23:20] rs1[19:15] funct3=000 rd[11:7] opcode=0001111`
- The decoder validates opcode `0001111` and `funct3 = 000` before accepting the remaining `FENCE` fields.
- Standard normal-fence encoding uses `fm=0000`, `pred`/`succ` as specified, `rs1=rd=0`.
- Reserved `fm` values, `pred`/`succ` combinations, and non-zero `rs1`/`rd` fields are accepted as normal fences (not `IllegalInstruction`).
- Behavior: no architectural memory effect; `pc = (pc + 4) mod 2^32`.

#### FENCE.TSO

- Compatibility encoding: `fm=1000`, `pred=RW` (`0011`), `succ=RW` (`0011`), `rs1=0`, `funct3=000`, `rd=0`, `opcode=0001111`, which is `0x8330000f`.
- Behavior: no architectural memory effect; `pc = (pc + 4) mod 2^32`.
- `FENCE.TSO` is not an additional RV32I base instruction, and `Ztso` is not implemented as a memory consistency model.
- Only `0x8330000f` is identified specifically as `FENCE.TSO`; other reserved `fm=1000` encodings with opcode `0001111` and `funct3=000` still execute as normal `FENCE` no-ops under the rules above.

Since this execution environment is synchronous, in-order, and single-hart, `FENCE` requires no additional consistency state.

### 5.9 Environment and System

#### ECALL

- Encoding: exact `0x00000073`
- Behavior: report `EnvironmentCall` as a distinct trap outcome (not an ordinary implementation failure)
- OPUS-0 performs no privileged trap entry and modifies no privileged state
- Trap value: `0` unless a later reporting policy defines otherwise
- PC remains at the `ECALL` instruction
- The instruction is not retired
- The host runner inspects the event and decides whether execution terminates or continues through an external mechanism

#### EBREAK

- Encoding: exact `0x00100073`
- Behavior: report `Breakpoint`
- The machine enters `HALTED_BREAKPOINT`
- Trap value: `0` unless a later reporting policy defines otherwise
- PC remains at the `EBREAK` instruction
- No register or memory change occurs
- The instruction is not retired

## 6. Misaligned Instruction Targets

RV32I uses IALIGN=32, so instruction addresses must be 4-byte aligned.

| Instruction case | Target calculation |
| --- | --- |
| Taken conditional branch | `(pc + sext(branch_offset)) mod 2^32` |
| JAL | `(pc + sext(jal_offset)) mod 2^32` |
| JALR | `((x[rs1] + sext(imm12)) mod 2^32) & ~1` |

If `target % 4 != 0`:

- `cause = InstructionAddressMisaligned`
- `trap_value = attempted target` (for `JALR`, after bit 0 is cleared)
- `pc` remains unchanged
- Pending `rd` writes are discarded
- The instruction is not retired

Not-taken branches do not evaluate or fault on their unused targets. The initial/reset PC must also be 4-byte aligned.

## 7. Trap and Fault Catalogue

OPUS-0 uses symbolic cause names because it implements no privilege modes or CSRs (in particular, there is no U/S/M-mode split for `EnvironmentCall`).

| Cause | Trigger | `trap_value` |
| --- | --- | --- |
| `InstructionAddressMisaligned` | Taken branch, `JAL`, or masked `JALR` target is not 4-byte aligned | Attempted 32-bit target (bit 0 cleared for `JALR`) |
| `InstructionAccessFault` | Any byte of `pc..pc+3` is outside the configured range or inaccessible | Faulting instruction `pc` |
| `IllegalInstruction` | Unsupported or malformed encoding | Complete 32-bit instruction word |
| `LoadAddressMisaligned` | `LH`/`LHU`/`LW` effective address has invalid alignment | Effective address |
| `LoadAccessFault` | Any byte of an aligned/byte load is outside the configured range | Effective address |
| `StoreAddressMisaligned` | `SH`/`SW` effective address has invalid alignment | Effective address |
| `StoreAccessFault` | Any byte of an aligned/byte store is outside the configured range | Effective address |
| `EnvironmentCall` | `ECALL` executes | `0` unless otherwise defined |
| `Breakpoint` | `EBREAK` executes | `0` unless otherwise defined |

Every fault record includes the faulting `pc`: `{ cause, pc, trap_value }`.

Architectural causes are distinct from simulator status:

- `IllegalInstruction`, misalignment faults, access faults, and `EnvironmentCall` are reported trap outcomes.
- `Breakpoint` is reported for `EBREAK`; it then maps to the terminal simulator status `HALTED_BREAKPOINT`.
- Halt status is not an ordinary fault record and must not be reported as `IllegalInstruction`.
- `ECALL` is distinct from `IllegalInstruction` and distinct from `Breakpoint`.

## 8. EBREAK Halt Convention

OPUS-0 does not implement privileged trap entry or breakpoint traps through CSRs and privileged state. It therefore defines a simulator-specific halt convention:

- `EBREAK` reports `Breakpoint` (`trap_value = 0`).
- Machine status becomes `HALTED_BREAKPOINT`.
- PC remains at the `EBREAK` address.
- No register or memory modification occurs.
- The instruction is not counted as retired.
- The host runner may terminate normally after observing `HALTED_BREAKPOINT`.
- Resuming requires the host runner to clear `HALTED_BREAKPOINT` and establish the next valid PC, typically the `EBREAK` address plus four.

Halted breakpoint is a simulator status, not an ordinary architectural fault. Illegal instructions, misalignment faults, access faults, and `EnvironmentCall` remain distinct execution conditions.
