cat > docs/TOOLCHAIN_PIPELINE.md <<'EOF'
# OPUS-0: RISC-V Cross-Compilation Pipeline

## 1. Objective

Validate the external RV32I assembly, linking, disassembly,
and raw-binary extraction workflow.

## 2. Toolchain

- Clang/LLVM 23.1.7
- LLD 23.1.7
- Target: riscv32-unknown-elf
- ISA: RV32I
- ABI: ILP32
- Endianness: Little-endian

## 3. Compilation Pipeline

### Assembly

clang --target=riscv32-unknown-elf \
  -march=rv32i -mabi=ilp32 -mno-relax \
  -c benchmarks/program.S -o program.o

Produces an ELF32 relocatable object containing
machine code, sections, symbols and relocation entries.

### Linking

ld.lld -m elf32lriscv --no-relax \
  -T scripts/link.ld -o program.elf program.o

Combines sections, assigns addresses, resolves symbols
and applies relocations.

### Binary Extraction

llvm-objcopy -O binary program.elf program.bin

Extracts the loadable section contents into a raw binary.

### Disassembly

llvm-objdump -d -M no-aliases,numeric program.elf

Displays the final machine instructions.

## 4. Verified Memory Layout

| Section | Address | Size |
|---------|---------|------|
| .text   | 0x00    | 28 B |
| .rodata | 0x1C    | 11 B |
| .data   | 0x28    | 4 B  |

Raw binary size: 44 bytes.

## 5. Relocation Verification

Object-file relocations:

- R_RISCV_PCREL_HI20 -> my_data
- R_RISCV_PCREL_LO12_I -> .Lpcrel_hi0

Final linked symbol:

my_data = 0x00000028

The AUIPC/ADDI sequence resolves the PC-relative
address of my_data.

P = 0x0C
S = 0x28
D = S - P = 0x1C

AUIPC establishes the PC-relative base.
ADDI adds the lower displacement.

## 6. Conclusion

The RV32I cross-compilation pipeline successfully
produces a relocatable object, linked ELF executable,
and non-empty raw binary.

Symbol relocation and final section placement
were verified through LLVM inspection tools.
EOF
