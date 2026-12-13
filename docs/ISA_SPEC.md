## Global Rules
- XLEN = 32. Registers x0..x31 (32-bit). All arithmetic wraps mod 2^32; no overflow traps.
- x0 reads as 0. Writes to x0 are discarded; the instruction still performs all
  other effects and can still fault.
- pc is 32-bit and must be 4-byte aligned (no compressed extension, IALIGN = 32).
- Memory: byte-addressed, little-endian, range <0x........ .. 0x........>.
  LW/SW require 4-byte alignment.
- Faults: LoadAddressMisaligned, StoreAddressMisaligned, InstructionTargetMisaligned,
  LoadAccessFault, StoreAccessFault, Breakpoint, IllegalInstruction.
- On any fault: no register/memory modification; pc unchanged; fault record
  {cause, pc, trap_value} produced.
- Branch/jump offsets are relative to the address of the branch/jump itself.

### ADD: Register - Register Addition
- **Format:** R
- **Encoding:** 0000000 | rs2 | rs1 | 000 | rd | 0110011
- **Syntax:** `add rd, rs1, rs2`
- **Semantics:**
    x[rd] = (x[rs1] + x[rs2]) mod 2³²; pc = pc + 4
- **Faults:** None
- **Example:** `add x3, x1, x2` = 0x002081B3

### SUB: Register - Register Subtraction
- **Format:** R
- **Encoding:** 0100000 | rs2 | rs1 | 000 | rd | 0110011
- **Syntax:** `sub rd, rs1, rs2`
- **Semantics:**
    x[rd] = (x[rs1] − x[rs2]) mod 2³²; pc = pc + 4
- **Faults:** None
- **Example:** `sub x3, x1, x2` = 0x402081B3

### ADDI: Add Immediate
- **Format:** I
- **Encoding:** imm[11:0] | rs1 | 000 | rd | 0010011
- **Syntax:** `addi rd, rs1, imm`
- **Immediate:** 12-bit signed, range −2048..+2047
- **Semantics:**
    x[rd] = (x[rs1] + sext(imm12)) mod 2³²; pc = pc + 4
- **Faults:** None
- **Example:** `addi x1, x0, 5` = 0x00500093

### LW: Load Word
- **Format:** I
- **Encoding:** imm[11:0] | rs1 | 010 | rd | 0000011
- **Syntax:** `lw rd, imm(rs1)`
- **Immediate:** 12-bit signed, range −2048..+2047
- **Semantics:**
    addr = (x[rs1] + sext(imm12)) mod 2³²; x[rd] = M[addr]; pc = pc + 4
- **Faults:** if addr % 4 != 0 -> LoadAddressMisaligned
  (fault raised before any state change)
- **Example:** `lw x1, 4(x2)` = 0x00412083

### SW: Store Word
- **Format:** S
- **Encoding:** imm[11:5] | rs2 | rs1 | 010 | imm[4:0] | 0100011
- **Syntax:** `sw rs2, imm(rs1)`
- **Immediate:** 12-bit signed, range −2048..+2047
- **Semantics:**
    addr = (x[rs1] + sext(imm12)) mod 2³²; M[addr] = x[rs2]; pc = pc + 4
- **Faults:** if addr % 4 != 0 -> StoreAddressMisaligned
  (fault raised before any state change)
- **Example:** `sw x1, 4(x2)` = 0x00112223

### BEQ: Branch if Equal
- **Format:** B
- **Encoding:** imm[12|10:5] | rs2 | rs1 | 000 | imm[4:1|11] | 1100011
- **Syntax:** `beq rs1, rs2, offset`
- **Offset:** 13-bit signed, bit 0 implicit 0, range −4096..+4094, even
- **Semantics:**
    if x[rs1] == x[rs2]: target = pc + sext(offset); pc = target
    else:                pc = pc + 4
- **Faults:** if taken AND target % 4 != 0 -> InstructionTargetMisaligned
  (fault raised before any state change; not-taken branches never fault)
- **Example:** `beq x1, x2, 2056` = 0x002084E3

### JAL: Jump and Link
- **Format:** J
- **Encoding:** imm[20|10:1|11|19:12] | rd | 1101111
- **Syntax:** `jal rd, offset`
- **Offset:** 21-bit signed, bit 0 implicit 0, range −1048576..+1048574, even
- **Semantics:**
    target = pc + sext(off21); x[rd] = pc + 4; pc = target
- **Faults:** if target % 4 != 0 -> InstructionTargetMisaligned
  (fault raised before any state change)
- **Example:** `jal x1, 8` = 0x008000EF

### JALR: Jump and Link Register
- **Format:** I
- **Encoding:** imm[11:0] | rs1 | 000 | rd | 1100111
- **Syntax:** `jalr rd, imm(rs1)`
- **Immediate:** 12-bit signed, range −2048..+2047
- **Semantics:**
    t = pc + 4; target = (x[rs1] + sext(imm12)) & ~1; pc = target; x[rd] = t
- **Faults:** if target % 4 != 0 -> InstructionTargetMisaligned
  (fault raised before any state change)
- **Example:** `jalr x1, 0(x2)` = 0x000100E7

### EBREAK: Environment Breakpoint
- **Format:** I
- **Encoding:** 000000000001 | 00000 | 000 | 00000 | 1110011
- **Syntax:** `ebreak`
- **Semantics:**
    Raises a breakpoint; no register write.
- **Faults:** Breakpoint
- **Example:** `ebreak` = 0x00100073

## Execution Order and Fault Precedence
Each instruction passes through: FETCH -> DECODE -> EXECUTE -> COMMIT.
A fault at DECODE or EXECUTE is pre-commit: no register write, no memory write,
no pc update, no cycle/retire count. pc stays at the faulting instruction.
Fault record = {cause, pc, trap_value}.

## Invalid Encodings
A word is valid iff it matches exactly one of the 9 patterns in full (opcode,
funct3, funct7; for EBREAK the entire word 0x00100073). Otherwise:
  cause = IllegalInstruction, trap_value = the 32-bit word.
- word[1:0] != 11 is illegal (no compressed instructions).
- Opcode with a wrong funct3 or funct7 is illegal (e.g. 0x02208133).
- EBREAK with nonzero rd/rs1/funct3, or any other imm, is illegal (e.g. 0x001000F3).
- ECALL (0x00000073) is illegal in this subset.
- 0x00000000 and 0xFFFFFFFF are always illegal.
"Illegal" means "not in this subset", not necessarily illegal in full RV32I.
Writing x0 (rd = x0) is valid and is never an encoding fault.
Decode faults take precedence over every execute-time fault.

## Misaligned Taken Target (FaultCode::InstructionTargetMisaligned)
IALIGN = 32, so pc is always 4-byte aligned. Applies to: taken BEQ, JAL, JALR.
  target = pc + sext(off)               (BEQ taken, JAL)
  target = (x[rs1] + sext(imm12)) & ~1  (JALR; mask applied BEFORE the check)
If target[1] == 1 (equivalently target % 4 != 0): fault.
Pre-commit: rd is NOT written (JAL/JALR link value discarded), pc unchanged,
cycles not incremented. trap_value = target. Not-taken BEQ never faults.
(The cycles rule is a simulator convention, not a hardware property.)

## EBREAK Halt Convention vs. RV32I Trap Spec
RV32I: EBREAK raises Breakpoint, sets mepc to its own address, transfers to mtvec,
and does not retire. This subset has no CSRs or handler, so:
  EBREAK halts the machine, status = HALTED_BREAKPOINT, cause = Breakpoint.
  pc is NOT advanced (stays at the EBREAK's address). No register/memory write.
  Not counted in cycles/retired (matches RV32I non-retirement).
  Halt = normal termination; faults = abnormal termination.
  Resuming requires an external pc += 4.