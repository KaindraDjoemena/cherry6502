# cherry6502

MOS 6502 CPU emulator in c++

## Live Demo
[![Apple 1 Emulator](apple1-cherry6502.png)](https://kaindradjoemena.github.io/Apple1-Cherry6502/)

## Status

- Functional
- Handles Interrupts
- Working on 100% cycle accuracy
- No illegal opcode implementation

## Tests

Download the test files listed and change the path to the test files in the corresponding scripts inside `tests/`

- Functional: https://github.com/Klaus2m5/6502_65C02_functional_tests/blob/master/bin_files/6502_functional_test.bin
- Interrupts: https://github.com/Klaus2m5/6502_65C02_functional_tests/blob/master/6502_interrupt_test.a65
- Cycle Accuracy: https://github.com/SingleStepTests/65x02/tree/main/6502/v1


### Current Cycle Accurate Opcodes: 0x[row][col]

| | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | A | B | C | D | E | F |
|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|
| **0** | v | v | X | X | X | v | ~ | X | X | v | v | X | X | v | ~ | X |
| **1** | ~ | v | X | X | X | v | ~ | X | v | v | v | X | X | v | ~ | X |
| **2** | v | v | X | X | v | v | ~ | X | v | v | v | X | v | v | ~ | X |
| **3** | ~ | v | X | X | X | v | ~ | X | v | v | v | X | X | v | ~ | X |
| **4** | v | v | X | X | X | v | ~ | X | X | v | v | X | v | v | ~ | X |
| **5** | ~ | v | X | X | X | v | ~ | X | v | v | v | X | X | v | ~ | X |
| **6** | X | ~ | X | X | X | ~ | ~ | X | v | ~ | v | X | v | ~ | ~ | X |
| **7** | ~ | ~ | X | X | X | ~ | ~ | X | v | ~ | v | X | X | ~ | ~ | X |
| **8** | X | v | X | X | v | v | v | X | v | X | v | X | v | v | v | X |
| **9** | ~ | v | X | X | v | v | v | X | v | v | v | X | X | v | X | X |
| **A** | v | v | v | X | v | v | v | X | v | v | v | X | v | v | v | X |
| **B** | ~ | v | X | X | v | v | v | X | v | v | v | X | v | v | v | X |
| **C** | v | v | X | X | v | v | X | X | v | v | v | X | v | v | X | X |
| **D** | ~ | v | X | X | X | v | X | X | v | v | v | X | X | v | X | X |
| **E** | v | v | X | X | v | v | X | X | v | v | v | X | v | v | X | X |
| **F** | ~ | v | X | X | X | v | X | X | v | v | v | X | X | v | X | X |

## References

- http://6502.org/users/obelisk/6502/
- https://www.pagetable.com/c64ref/6502/#
