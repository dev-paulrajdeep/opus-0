# OPUS-0 Architecture

## Instruction Execution Flow

```mermaid
flowchart TD
    A["Architectural State<br/>PC, Registers, Memory"] --> B["FETCH<br/>Read 32-bit instruction"]
    B --> C["DECODE<br/>Identify instruction and operands"]
    C --> D["COMPUTE<br/>Calculate result and next state"]
    D --> E["VALIDATE<br/>Check alignment, range, and faults"]
    E -->|Valid| F["COMMIT<br/>Update registers, memory, and PC"]
    E -->|Fault| G["TRAP<br/>Report fault, preserve state"]
    F --> A
```

## Architectural Components

- **CPU:** Owns the architectural state and instruction execution.
- **Decoder:** Interprets instruction encodings.
- **Register File:** Models x0–x31.
- **Memory:** Provides byte-addressable memory.
- **Execution Engine:** Coordinates instruction execution.
- **Trap System:** Reports architectural exceptions.
