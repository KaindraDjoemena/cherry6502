#include "cherry6502/cpu.h"

#include "cherry6502/bus.h"

namespace ch6502
{


CPU::CPU(Bus& b)
: bus(b)
{
    for (int i = 0; i < 256; i++)
    {
        m_opLUT[i] = { &CPU::OP_NOP, { &CPU::dummyRead }, 2 }; 
    }

/*      LOAD        */
// LDA: Memory to Accumulator
    m_opLUT[0xA9] = { &CPU::OP_LDA, { &CPU::fetchImmAndEx }, 2 };                                                   // Immediate
    m_opLUT[0xAD] = { &CPU::OP_LDA, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddrAndEx }, 4 };             // Absolute
    m_opLUT[0xBD] = { &CPU::OP_LDA, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrXAndEx }, 4 /*+p*/};   // X-Indexed Absolute
    m_opLUT[0xB9] = { &CPU::OP_LDA, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrYAndEx }, 4 /*+p*/};   // Y-Indexed Absolute
    m_opLUT[0xA5] = { &CPU::OP_LDA, { &CPU::fetchAddrZP, &CPU::readAddrAndEx }, 3 };                                // Zero Page
    m_opLUT[0xB5] = { &CPU::OP_LDA, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddrAndEx }, 4 };               // X-Indexed Zero Page
    m_opLUT[0xA1] = { &CPU::OP_LDA, { &CPU::fetchAddrZP, &CPU::calcZPX, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readAddrAndEx}, 6 };     // X-Indexed Zero Page Indirect
    m_opLUT[0xB1] = { &CPU::OP_LDA, { &CPU::fetchAddrZP, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readOffAddrYAndEx} , 5 /*+p*/};                // Zero Page Indirect Y-Indexed
// LDX: Memory to X
    m_opLUT[0xA2] = { &CPU::OP_LDX, { &CPU::fetchImmAndEx }, 2 };                                                   // Immediate
    m_opLUT[0xAE] = { &CPU::OP_LDX, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddrAndEx }, 4 };             // Absolute
    m_opLUT[0xBE] = { &CPU::OP_LDX, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrYAndEx }, 4 /*+p*/};   // Y-Indexed Absolute
    m_opLUT[0xA6] = { &CPU::OP_LDX, { &CPU::fetchAddrZP, &CPU::readAddrAndEx }, 3 };                                // Zero Page
    m_opLUT[0xB6] = { &CPU::OP_LDX, { &CPU::fetchAddrZP, &CPU::calcZPYAddr, &CPU::readAddrAndEx }, 4 };               // Y-Indexed Zero Page
// LDY: Memory to Y
    m_opLUT[0xA0] = { &CPU::OP_LDY, { &CPU::fetchImmAndEx }, 2 };                                                   // Immediate
    m_opLUT[0xAC] = { &CPU::OP_LDY, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddrAndEx }, 4 };             // Absolute
    m_opLUT[0xBC] = { &CPU::OP_LDY, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrXAndEx }, 4 /*+p*/};   // X-Indexed Absolute
    m_opLUT[0xA4] = { &CPU::OP_LDY, { &CPU::fetchAddrZP, &CPU::readAddrAndEx }, 3 };                                // Zero Page
    m_opLUT[0xB4] = { &CPU::OP_LDY, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddrAndEx }, 4 };               // X-Indexed Zero Page
// STA: Accumulator to Memory
    m_opLUT[0x8D] = { &CPU::OP_STA, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::writeAddrAndEx }, 4 };                        // Absolute
    m_opLUT[0x9D] = { &CPU::OP_STA, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::calcAbsX, &CPU::writeAddrAndEx }, 5};    // X-Indexed Absolute
    m_opLUT[0x99] = { &CPU::OP_STA, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::calcAbsY, &CPU::writeAddrAndEx }, 5};    // Y-Indexed Absolute
    m_opLUT[0x85] = { &CPU::OP_STA, { &CPU::fetchAddrZP, &CPU::writeAddrAndEx }, 3 };                                           // Zero Page
    m_opLUT[0x95] = { &CPU::OP_STA, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::writeAddrAndEx }, 4 };                          // X-Indexed Zero Page
    m_opLUT[0x81] = { &CPU::OP_STA, { &CPU::fetchAddrZP, &CPU::calcZPX, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::writeAddrAndEx }, 6 };       // X-Indexed Zero Page Indirect
    m_opLUT[0x91] = { &CPU::OP_STA, { &CPU::fetchAddrZP, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::calcAbsY, &CPU::writeAddrAndEx } , 6};    // Zero Page Indirect Y-Indexed
// STX: X to Memory
    m_opLUT[0x8E] = { &CPU::OP_STX, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::writeAddrAndEx }, 4 };    // Absolute
    m_opLUT[0x86] = { &CPU::OP_STX, { &CPU::fetchAddrZP, &CPU::writeAddrAndEx}, 3 };                        // Zero Page
    m_opLUT[0x96] = { &CPU::OP_STX, { &CPU::fetchAddrZP, &CPU::calcZPYAddr, &CPU::writeAddrAndEx }, 4 };      // Y-Indexed Zero Page
// STY: Y to Memory
    m_opLUT[0x8C] = { &CPU::OP_STY, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::writeAddrAndEx }, 4 };    // Absolute
    m_opLUT[0x84] = { &CPU::OP_STY, { &CPU::fetchAddrZP, &CPU::writeAddrAndEx }, 3 };                       // Zero Page
    m_opLUT[0x94] = { &CPU::OP_STY, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::writeAddrAndEx }, 4 };      // X-Indexed Zero Page

/*      TRANSFER        */
// TAX: Accumulator to X
    m_opLUT[0xAA] = { &CPU::OP_TAX, { &CPU::dummyReadAndEx }, 2 };     // Implied
// TXA: X to Accumulator
    m_opLUT[0x8A] = { &CPU::OP_TXA, { &CPU::dummyReadAndEx }, 2 };     // Implied
// TAY: Accumulator to Y
    m_opLUT[0xA8] = { &CPU::OP_TAY, { &CPU::dummyReadAndEx }, 2 };     // Implied
// TYA: Y to Accumulator
    m_opLUT[0x98] = { &CPU::OP_TYA, { &CPU::dummyReadAndEx }, 2 };     // Implied
// TSX: Stack Pointer to X
    m_opLUT[0xBA] = { &CPU::OP_TSX, { &CPU::dummyReadAndEx }, 2 };     // Implied
// TXS: X to Stack Pointer
    m_opLUT[0x9A] = { &CPU::OP_TXS, { &CPU::dummyReadAndEx }, 2 };     // Implied

/*      STACK       */
// PHA: Push Accumulator to Stack
    m_opLUT[0x48] = { &CPU::OP_PHA, { &CPU::dummyRead, &CPU::dummyReadAndEx }, 3 };                       // Implied
// PHP: Push Processor Status to Stack
    m_opLUT[0x08] = { &CPU::OP_PHP, { &CPU::dummyRead, &CPU::dummyReadAndEx }, 3 };                       // Implied
// PLA: Pull Accumulator from Stack
    m_opLUT[0x68] = { &CPU::OP_NOP, { &CPU::dummyRead, &CPU::dummyReadStack, &CPU::pullA }, 4 };      // Implied
// PLP: Pull Processor Status from Stack
    m_opLUT[0x28] = { &CPU::OP_NOP, { &CPU::dummyRead, &CPU::dummyReadStack, &CPU::pullP }, 4 };      // Implied

/*      SHIFT       */
// ASL: Arithmetic Shift Left
    m_opLUT[0x0A] = { &CPU::OP_ASL_ACC, { &CPU::dummyReadAndEx }, 2 };                                     // Accumulator
    m_opLUT[0x0E] = { &CPU::OP_ASL, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 6 };                       // Absolute
    m_opLUT[0x1E] = { &CPU::OP_ASL, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::calcAbsX, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 7 };  // X-Indexed Absolute
    m_opLUT[0x06] = { &CPU::OP_ASL, { &CPU::fetchAddrZP, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 5 };                                          // Zero Page
    m_opLUT[0x16] = { &CPU::OP_ASL, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 6 };                         // X-Indexed Zero Page
// LSR: Logical Shift Right
    m_opLUT[0x4A] = { &CPU::OP_LSR_ACC, { &CPU::dummyReadAndEx }, 2 };                                     // Accumulator
    m_opLUT[0x4E] = { &CPU::OP_LSR, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 6 };                       // Absolute
    m_opLUT[0x5E] = { &CPU::OP_LSR, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::calcAbsX, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 7 };  // X-Indexed Absolute
    m_opLUT[0x46] = { &CPU::OP_LSR, { &CPU::fetchAddrZP, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 5 };                                          // Zero Page
    m_opLUT[0x56] = { &CPU::OP_LSR, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 6 };                         // X-Indexed Zero Page
// ROL: Rotate Left
    m_opLUT[0x2A] = { &CPU::OP_ROL_ACC, { &CPU::dummyReadAndEx }, 2 };                                     // Accumulator
    m_opLUT[0x2E] = { &CPU::OP_ROL, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 6 };                       // Absolute
    m_opLUT[0x3E] = { &CPU::OP_ROL, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::calcAbsX, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 7 };  // X-Indexed Absolute  
    m_opLUT[0x26] = { &CPU::OP_ROL, { &CPU::fetchAddrZP, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 5 };                                          // Zero Page
    m_opLUT[0x36] = { &CPU::OP_ROL, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 6 };                         // X-Indexed Zero Page
// ROR: Rotate right
    m_opLUT[0x6A] = { &CPU::OP_ROR_ACC, { &CPU::dummyReadAndEx }, 2 };                                     // Accumulator
    m_opLUT[0x6E] = { &CPU::OP_ROR, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 6 };                       // Absolute
    m_opLUT[0x7E] = { &CPU::OP_ROR, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::calcAbsX, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 7 };  // X-Indexed Absolute 
    m_opLUT[0x66] = { &CPU::OP_ROR, { &CPU::fetchAddrZP, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 5 };                                          // Zero Page
    m_opLUT[0x76] = { &CPU::OP_ROR, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 6 };                         // X-Indexed Zero Page

/*      LOGIC     */
// AND: Memory & Accumulator
    m_opLUT[0x29] = { &CPU::OP_AND, { &CPU::fetchImmAndEx }, 2 };                                                   // Immediate
    m_opLUT[0x2D] = { &CPU::OP_AND, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddrAndEx }, 4 };             // Absolute
    m_opLUT[0x3D] = { &CPU::OP_AND, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrXAndEx }, 4 /*+p*/};   // X-Indexed Absolute
    m_opLUT[0x39] = { &CPU::OP_AND, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrYAndEx }, 4 /*+p*/};   // Y-Indexed Absolute
    m_opLUT[0x25] = { &CPU::OP_AND, { &CPU::fetchAddrZP, &CPU::readAddrAndEx }, 3 };                                // Zero Page
    m_opLUT[0x35] = { &CPU::OP_AND, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddrAndEx }, 4 };               // X-Indexed Zero Page
    m_opLUT[0x21] = { &CPU::OP_AND, { &CPU::fetchAddrZP, &CPU::calcZPX, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readAddrAndEx}, 6 };     // X-Indexed Zero Page Indirect
    m_opLUT[0x31] = { &CPU::OP_AND, { &CPU::fetchAddrZP, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readOffAddrYAndEx} , 5 /*+p*/};                // Zero Page Indirect Y-Indexed
// BIT:
    m_opLUT[0x2C] = { &CPU::OP_BIT, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddrAndEx }, 4 };             // Absolute
    m_opLUT[0x24] = { &CPU::OP_BIT, { &CPU::fetchAddrZP, &CPU::readAddrAndEx }, 3 };                                // Zero Page
// EOR: Memory ^ Accumulator
    m_opLUT[0x49] = { &CPU::OP_EOR, { &CPU::fetchImmAndEx }, 2 };                                                   // Immediate
    m_opLUT[0x4D] = { &CPU::OP_EOR, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddrAndEx }, 4 };             // Absolute
    m_opLUT[0x5D] = { &CPU::OP_EOR, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrXAndEx }, 4 /*+p*/};   // X-Indexed Absolute
    m_opLUT[0x59] = { &CPU::OP_EOR, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrYAndEx }, 4 /*+p*/};   // Y-Indexed Absolute
    m_opLUT[0x45] = { &CPU::OP_EOR, { &CPU::fetchAddrZP, &CPU::readAddrAndEx }, 3 };                                // Zero Page
    m_opLUT[0x55] = { &CPU::OP_EOR, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddrAndEx }, 4 };               // X-Indexed Zero Page
    m_opLUT[0x41] = { &CPU::OP_EOR, { &CPU::fetchAddrZP, &CPU::calcZPX, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readAddrAndEx}, 6 };     // X-Indexed Zero Page Indirect
    m_opLUT[0x51] = { &CPU::OP_EOR, { &CPU::fetchAddrZP, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readOffAddrYAndEx} , 5 /*+p*/};                // Zero Page Indirect Y-Indexed
// ORA: Memory | Accumulator
    m_opLUT[0x09] = { &CPU::OP_ORA, { &CPU::fetchImmAndEx }, 2 };                                                   // Immediate
    m_opLUT[0x0D] = { &CPU::OP_ORA, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddrAndEx }, 4 };             // Absolute
    m_opLUT[0x1D] = { &CPU::OP_ORA, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrXAndEx }, 4 /*+p*/};   // X-Indexed Absolute
    m_opLUT[0x19] = { &CPU::OP_ORA, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrYAndEx }, 4 /*+p*/};   // Y-Indexed Absolute
    m_opLUT[0x05] = { &CPU::OP_ORA, { &CPU::fetchAddrZP, &CPU::readAddrAndEx }, 3 };                                // Zero Page
    m_opLUT[0x15] = { &CPU::OP_ORA, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddrAndEx }, 4 };               // X-Indexed Zero Page
    m_opLUT[0x01] = { &CPU::OP_ORA, { &CPU::fetchAddrZP, &CPU::calcZPX, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readAddrAndEx}, 6 };     // X-Indexed Zero Page Indirect
    m_opLUT[0x11] = { &CPU::OP_ORA, { &CPU::fetchAddrZP, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readOffAddrYAndEx} , 5 /*+p*/};                // Zero Page Indirect Y-Indexed

/*      ARITHMETIC      */
// ADC: Add Memory to Accumulator with Carry
    m_opLUT[0x69] = { &CPU::OP_ADC, { &CPU::fetchImmAndEx }, 2 };                                                   // Immediate
    m_opLUT[0x6D] = { &CPU::OP_ADC, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddrAndEx }, 4 };             // Absolute
    m_opLUT[0x7D] = { &CPU::OP_ADC, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrXAndEx }, 4 /*+p*/};   // X-Indexed Absolute
    m_opLUT[0x79] = { &CPU::OP_ADC, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrYAndEx }, 4 /*+p*/};   // Y-Indexed Absolute
    m_opLUT[0x65] = { &CPU::OP_ADC, { &CPU::fetchAddrZP, &CPU::readAddrAndEx }, 3 };                                // Zero Page
    m_opLUT[0x75] = { &CPU::OP_ADC, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddrAndEx }, 4 };               // X-Indexed Zero Page
    m_opLUT[0x61] = { &CPU::OP_ADC, { &CPU::fetchAddrZP, &CPU::calcZPX, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readAddrAndEx}, 6 };     // X-Indexed Zero Page Indirect
    m_opLUT[0x71] = { &CPU::OP_ADC, { &CPU::fetchAddrZP, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readOffAddrYAndEx} , 5 /*+p*/};                // Zero Page Indirect Y-Indexed
// CMP: Compare Memory and Accumulator
    m_opLUT[0xC9] = { &CPU::OP_CMP, { &CPU::fetchImmAndEx }, 2 };                                                   // Immediate
    m_opLUT[0xCD] = { &CPU::OP_CMP, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddrAndEx }, 4 };             // Absolute
    m_opLUT[0xDD] = { &CPU::OP_CMP, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrXAndEx }, 4 /*+p*/};   // X-Indexed Absolute
    m_opLUT[0xD9] = { &CPU::OP_CMP, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrYAndEx }, 4 /*+p*/};   // Y-Indexed Absolute
    m_opLUT[0xC5] = { &CPU::OP_CMP, { &CPU::fetchAddrZP, &CPU::readAddrAndEx }, 3 };                                // Zero Page
    m_opLUT[0xD5] = { &CPU::OP_CMP, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddrAndEx }, 4 };               // X-Indexed Zero Page
    m_opLUT[0xC1] = { &CPU::OP_CMP, { &CPU::fetchAddrZP, &CPU::calcZPX, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readAddrAndEx}, 6 };     // X-Indexed Zero Page Indirect
    m_opLUT[0xD1] = { &CPU::OP_CMP, { &CPU::fetchAddrZP, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readOffAddrYAndEx} , 5 /*+p*/};                // Zero Page Indirect Y-Indexed
// CPX: Compare Memory to X
    m_opLUT[0xE0] = { &CPU::OP_CPX, { &CPU::fetchImmAndEx }, 2 };                                                   // Immediate
    m_opLUT[0xEC] = { &CPU::OP_CPX, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddrAndEx }, 4 };             // Absolute
    m_opLUT[0xE4] = { &CPU::OP_CPX, { &CPU::fetchAddrZP, &CPU::readAddrAndEx }, 3 };                                // Zero Page
// CPY: Compare Memory to Y
    m_opLUT[0xC0] = { &CPU::OP_CPY, { &CPU::fetchImmAndEx }, 2 };                                                   // Immediate
    m_opLUT[0xCC] = { &CPU::OP_CPY, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddrAndEx }, 4 };             // Absolute
    m_opLUT[0xC4] = { &CPU::OP_CPY, { &CPU::fetchAddrZP, &CPU::readAddrAndEx }, 3 };                                // Zero Page
// SBC: Subtract Memory from Accumulator with Borrow
    m_opLUT[0xE9] = { &CPU::OP_SBC, { &CPU::fetchImmAndEx }, 2 };                                                   // Immediate
    m_opLUT[0xED] = { &CPU::OP_SBC, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddrAndEx }, 4 };             // Absolute
    m_opLUT[0xFD] = { &CPU::OP_SBC, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrXAndEx }, 4 /*+p*/};   // X-Indexed Absolute
    m_opLUT[0xF9] = { &CPU::OP_SBC, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readOffAddrYAndEx }, 4 /*+p*/};   // Y-Indexed Absolute
    m_opLUT[0xE5] = { &CPU::OP_SBC, { &CPU::fetchAddrZP, &CPU::readAddrAndEx }, 3 };                                // Zero Page
    m_opLUT[0xF5] = { &CPU::OP_SBC, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddrAndEx }, 4 };               // X-Indexed Zero Page
    m_opLUT[0xE1] = { &CPU::OP_SBC, { &CPU::fetchAddrZP, &CPU::calcZPX, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readAddrAndEx}, 6 };     // X-Indexed Zero Page Indirect
    m_opLUT[0xF1] = { &CPU::OP_SBC, { &CPU::fetchAddrZP, &CPU::fetchAddrZPLo, &CPU::fetchAddrZPHi, &CPU::readOffAddrYAndEx} , 5 /*+p*/};                // Zero Page Indirect Y-Indexed

/*      INCREMENT       */
// DEC: Decrement Memory by 1
    m_opLUT[0xCE] = { &CPU::OP_DEC, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 6 };                       // Absolute
    m_opLUT[0xDE] = { &CPU::OP_DEC, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::calcAbsX, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 7 };  // X-Indexed Absolute 
    m_opLUT[0xC6] = { &CPU::OP_DEC, { &CPU::fetchAddrZP, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 5 };                                          // Zero Page
    m_opLUT[0xD6] = { &CPU::OP_DEC, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 6 };                         // X-Indexed Zero Page
// DEX: Decrement X by 1
    m_opLUT[0xCA] = { &CPU::OP_DEX, { &CPU::dummyReadAndEx }, 2 };
// DEY: Decrement Y by 1
    m_opLUT[0x88] = { &CPU::OP_DEY, { &CPU::dummyReadAndEx }, 2 };
// INC: Increment Memory by 1
    m_opLUT[0xEE] = { &CPU::OP_INC, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 6 };                       // Absolute
    m_opLUT[0xFE] = { &CPU::OP_INC, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::calcAbsX, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 7 };  // X-Indexed Absolute 
    m_opLUT[0xE6] = { &CPU::OP_INC, { &CPU::fetchAddrZP, &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 5 };                                          // Zero Page
    m_opLUT[0xF6] = { &CPU::OP_INC, { &CPU::fetchAddrZP, &CPU::calcZPXAddr , &CPU::readAddr, &CPU::writeAddrAndEx, &CPU::writeAddr }, 6 };                         // X-Indexed Zero Page
// INX: Increment X by 1
    m_opLUT[0xE8] = { &CPU::OP_INX, { &CPU::dummyReadAndEx }, 2 };
// INY: Increment Y by 1
    m_opLUT[0xC8] = { &CPU::OP_INY, { &CPU::dummyReadAndEx }, 2 };
    
/*      CONTROL     */
// BRK: Break
    m_opLUT[0x00] = { &CPU::OP_NOP, { &CPU::fetchAndDiscard, &CPU::pushPCHi, &CPU::pushPCLo, &CPU::pushPBRK, &CPU::fetchVectorLo, &CPU::fetchVectorHi }, 7 };
// JPM: Jump
    m_opLUT[0x4C] = { &CPU::OP_JMP, { &CPU::fetchAddrLo, &CPU::fetchAddrHiAndJMP }, 3 };      // Absolute
    m_opLUT[0x6c] = { &CPU::OP_JMP, { &CPU::fetchAddrLo, &CPU::fetchAddrHi, &CPU::readPtrLo, &CPU::fetchPtrHiAndJMP }, 5 };      // Absolute Indirect
// JSR: Jump to Sub Routine
    m_opLUT[0x20] = { &CPU::OP_JSR, { &CPU::fetchAddrLo, &CPU::dummyReadStack, &CPU::pushPCHi, &CPU::pushPCLo, &CPU::fetchAddrHiAndJMP }, 6 };
// RTI: Return from Interrupt
    m_opLUT[0x40] = { &CPU::OP_NOP, { &CPU::dummyRead, &CPU::dummyReadStack, &CPU::pullP, &CPU::pullPCLo, &CPU::pullPCHi }, 6 };
// RTS: Return from Sub Routine
    m_opLUT[0x60] = { &CPU::OP_RTS, { &CPU::dummyRead, &CPU::dummyReadStack, &CPU::pullPCLo, &CPU::pullPCHi, &CPU::incPC }, 6 };

/*      BRANCH      */
    m_opLUT[0x90] = { &CPU::OP_BCC, { &CPU::checkBranch }, 2 /*+t+p*/};
    m_opLUT[0xB0] = { &CPU::OP_BCS, { &CPU::checkBranch }, 2 /*+t+p*/};
    m_opLUT[0xF0] = { &CPU::OP_BEQ, { &CPU::checkBranch }, 2 /*+t+p*/};
    m_opLUT[0x30] = { &CPU::OP_BMI, { &CPU::checkBranch }, 2 /*+t+p*/};
    m_opLUT[0xD0] = { &CPU::OP_BNE, { &CPU::checkBranch }, 2 /*+t+p*/};
    m_opLUT[0x10] = { &CPU::OP_BPL, { &CPU::checkBranch }, 2 /*+t+p*/};
    m_opLUT[0x50] = { &CPU::OP_BVC, { &CPU::checkBranch }, 2 /*+t+p*/};
    m_opLUT[0x70] = { &CPU::OP_BVS, { &CPU::checkBranch }, 2 /*+t+p*/};

/*      FLAGS       */
    m_opLUT[0x18] = { &CPU::OP_CLC, { &CPU::dummyReadAndEx }, 2 };     // Implied
    m_opLUT[0x38] = { &CPU::OP_SEC, { &CPU::dummyReadAndEx }, 2 };     // Implied
    m_opLUT[0x58] = { &CPU::OP_CLI, { &CPU::dummyReadAndEx }, 2 };     // Implied
    m_opLUT[0x78] = { &CPU::OP_SEI, { &CPU::dummyReadAndEx }, 2 };     // Implied
    m_opLUT[0xB8] = { &CPU::OP_CLV, { &CPU::dummyReadAndEx }, 2 };     // Implied
    m_opLUT[0xD8] = { &CPU::OP_CLD, { &CPU::dummyReadAndEx }, 2 };     // Implied
    m_opLUT[0xF8] = { &CPU::OP_SED, { &CPU::dummyReadAndEx }, 2 };     // Implied

/*      INTERRUPT SEQUENCE      */
    m_irqSeq = { &CPU::OP_NOP, { &CPU::dummyRead, &CPU::pushPCHi, &CPU::pushPCLo, &CPU::pushPIRQ, &CPU::fetchVectorLo, &CPU::fetchVectorHi }, 7 };
    m_nmiSeq = { &CPU::OP_NOP, { &CPU::dummyRead, &CPU::pushPCHi, &CPU::pushPCLo, &CPU::pushPNMI, &CPU::fetchVectorLoNMI, &CPU::fetchVectorHiNMI }, 7 };
}


void CPU::fetchAddrLo()
{
    m_addrAbs = (m_addrAbs & 0xFF00) | bus.read(m_PC++);
}

void CPU::fetchAddrHi()
{
    m_addrAbs = (m_addrAbs & 0x00FF) | (bus.read(m_PC++) << 8);
}

void CPU::fetchAndDiscard()
{
    bus.read(m_PC++);
}

void CPU::fetchAddrHiAndJMP()
{
    m_addrAbs = (m_addrAbs & 0x00FF) | (bus.read(m_PC++) << 8);
    m_PC = m_addrAbs;
}

void CPU::fetchAddrZP()
{
    m_addrZP  = bus.read(m_PC++); 
    m_addrAbs = m_addrZP;
}

void CPU::fetchAddrZPLo()
{
    m_addrAbs = (m_addrAbs & 0xFF00) | bus.read(m_addrZP);
}

void CPU::fetchAddrZPHi()
{
    m_addrAbs = (m_addrAbs & 0x00FF) | (bus.read((m_addrZP + 1) & 0xFF) << 8);
}

void CPU::fetchImmAndEx()
{
    m_fetched = bus.read(m_PC++);
    (this->*m_currInstr.op)();
}

void CPU::fetchVectorLo()
{
    m_addrAbs = bus.read(0xFFFE);
}

void CPU::fetchVectorHi()
{
    m_addrAbs = (m_addrAbs & 0x00FF) | (bus.read(0xFFFF) << 8);
    m_PC = m_addrAbs;
    m_P |= Flags::I; 
}

void CPU::fetchPtrHiAndJMP()
{
    uint16_t ptr = m_addrAbs;
    
    // 6502 page wrap around bug
    uint16_t nextPtr = (ptr & 0xFF00) | ((ptr + 1) & 0x00FF); 
    
    uint8_t hi = bus.read(nextPtr);

    m_PC = (hi << 8) | m_fetched; 
}

void CPU::fetchVectorLoNMI()
{
    m_addrAbs = bus.read(0xFFFA);
}

void CPU::fetchVectorHiNMI()
{
    m_addrAbs = (m_addrAbs & 0x00FF) | (bus.read(0xFFFB) << 8);
    m_PC = m_addrAbs;
    m_P |= Flags::I;
}


void CPU::readAddrAndEx()
{
    m_fetched = bus.read(m_addrAbs);
    (this->*m_currInstr.op)();
}

void CPU::readOffAddrXAndEx()
{
    uint16_t base = m_addrAbs;
    m_addrAbs += m_X;
    
    if ((base & 0xFF00) != (m_addrAbs & 0xFF00))
    {
        bus.read((base & 0xFF00) | (m_addrAbs & 0x00FF));
        
        for (int i = m_currInstr.totalCycles; i > m_cycles; --i)
        {
            m_currInstr.steps[i] = m_currInstr.steps[i - 1];
        }
        
        m_currInstr.steps[m_cycles] = &CPU::readAddrAndEx;
        
        m_currInstr.totalCycles++;
    }
    else 
    {
        m_fetched = bus.read(m_addrAbs);
        (this->*m_currInstr.op)();
    }
}

void CPU::readOffAddrYAndEx()
{
    uint16_t base = m_addrAbs;
    m_addrAbs += m_Y;
    
    if ((base & 0xFF00) != (m_addrAbs & 0xFF00))
    {
        bus.read((base & 0xFF00) | (m_addrAbs & 0x00FF));

        for (int i = m_currInstr.totalCycles; i > m_cycles; --i)
        {
            m_currInstr.steps[i] = m_currInstr.steps[i - 1];
        }
        
        m_currInstr.steps[m_cycles] = &CPU::readAddrAndEx;
        
        m_currInstr.totalCycles++;
    }
    else 
    {
        m_fetched = bus.read(m_addrAbs);
        (this->*m_currInstr.op)();
    }
}

void CPU::readAddr()
{
    m_fetched = bus.read(m_addrAbs);
}

void CPU::readPtrLo()
{
    m_fetched = bus.read(m_addrAbs);
}


void CPU::writeAddrAndEx()
{
    (this->*m_currInstr.op)();
    bus.write(m_addrAbs, m_fetched);
}

void CPU::writeAddr()
{
    bus.write(m_addrAbs, m_fetched);
}


void CPU::calcAbsX()
{
    bus.read((m_addrAbs & 0xFF00) | ((m_addrAbs + m_X) & 0x00FF));
    m_addrAbs += m_X;
}

void CPU::calcAbsY()
{
    bus.read((m_addrAbs & 0xFF00) | ((m_addrAbs + m_Y) & 0x00FF));
    m_addrAbs += m_Y;
}

void CPU::calcZPX()
{
    bus.read(m_addrZP);
    m_addrZP = (m_addrZP + m_X) & 0x00FF; 
}

void CPU::calcIndirectZPY()
{
    bus.read(m_addrZP);
    m_addrZP = (m_addrZP + m_Y) & 0x00FF; 
}

void CPU::calcZPXAddr ()
{
    bus.read(m_addrZP);
    m_addrAbs = (m_addrZP + m_X) & 0x00FF;
}

void CPU::calcZPYAddr()
{
    bus.read(m_addrZP);
    m_addrAbs = (m_addrZP + m_Y) & 0x00FF;
}


void CPU::pushPCHi()
{
    bus.write(0x0100 + m_SP--, (m_PC >> 8) & 0xFF);
}

void CPU::pushPCLo()
{
    bus.write(0x0100 + m_SP--, m_PC & 0xFF);
}

void CPU::pushPBRK()
{
    bus.write(0x0100 + m_SP--, m_P | 0x30);
}

void CPU::pushPIRQ()
{
    bus.write(0x0100 + m_SP--, (m_P & 0xEF) | 0x20);
}

void CPU::pushPNMI()
{
    bus.write(0x0100 + m_SP--, (m_P & ~0x10) | 0x20);
}


void CPU::pullA()
{
    m_A = bus.read(0x0100 + ++m_SP);
    setZNFlags(m_A);
}

void CPU::pullP()
{
    uint8_t pulled = bus.read(0x0100 + ++m_SP);
    m_P = (pulled & 0xEF) | 0x20; 
}

void CPU::pullPCLo()
{
    m_PC = (m_PC & 0xFF00) | bus.read(0x0100 + ++m_SP);
}

void CPU::pullPCHi()
{
    m_PC = (m_PC & 0x00FF) | (bus.read(0x0100 + ++m_SP) << 8);
}


void CPU::dummyRead()
{
    bus.read(m_PC);
}

void CPU::dummyReadAndEx()
{
    bus.read(m_PC);
    (this->*m_currInstr.op)();
}

void CPU::dummyReadStack()
{
    bus.read(0x0100 + m_SP);
}

void CPU::pullAndEx()
{
    m_SP++;
    (this->*m_currInstr.op)();
}


void CPU::incPC()
{
    m_PC++;
}

void CPU::checkBranch()
{
    int8_t offset = (int8_t)bus.read(m_PC++);

    (this->*m_currInstr.op)();

    if (m_branchTaken)
    {
        m_fetched = (uint8_t)offset;

        m_currInstr.steps[m_cycles] = &CPU::branchTaken;
        m_currInstr.totalCycles = 3;
    }
}

void CPU::branchTaken()
{
    uint16_t oldPC = m_PC;

    m_PC += (int8_t)m_fetched; 

    bus.read((oldPC & 0xFF00) | (m_PC & 0x00FF));

    if ((oldPC & 0xFF00) != (m_PC & 0xFF00))
    {
        m_currInstr.totalCycles = 4;
        m_currInstr.steps[2] = &CPU::branchFixHi;
    }
}

void CPU::branchFixHi()
{
    bus.read(m_PC);
}



void CPU::reset()
{
    uint8_t lo = bus.read(0xFFFC);
    uint8_t hi = bus.read(0xFFFD);
    m_PC = (hi << 8) | lo;
    
    m_A = m_X = m_Y = 0;
    m_SP = 0xFD;
    m_P = 0x00 | Flags::I;
    m_cycles = 0;

    m_nmiPend  = false;
    m_nmiPend2 = false;
    m_nmiPend3 = false;
    m_irqPend  = false;
    m_nmiPrev  = m_nmiActive;
}

void CPU::tick()
{
    if (m_cycles == 0)
    {
        if (m_nmiPend)
        {
            m_nmiPend = false;
            m_nmiPend2 = false;
            m_nmiPend3 = false;
            m_nmiPrev  = m_nmiActive;
            m_currInstr = m_nmiSeq;
            bus.read(m_PC);
        }
        else if (m_irqPend)
        {
            m_irqPend = false;
            m_currInstr = m_irqSeq;
            bus.read(m_PC);
        }
        else
        {
            uint8_t opcode = bus.read(m_PC++);
            m_currInstr = m_opLUT[opcode];
        }
    }
    else
    {
        (this->*m_currInstr.steps[m_cycles - 1])();
    }

    m_cycles++;
    if (m_cycles == m_currInstr.totalCycles)
    {
        m_cycles = 0;

        if (m_nmiPend2)
        {
            m_nmiPend = true;
            m_nmiPend2 = false;
        }
        
        if (m_nmiPend3)
        {
            m_nmiPend2 = true;
            m_nmiPend3 = false;
        }

        if (m_nmiActive && !m_nmiPrev)
        {
            m_nmiPend3 = true;
        }

        m_nmiPrev = m_nmiActive;
        m_irqPend = m_irqActive && !(m_P & Flags::I);
    }
    else
    {
        if (m_nmiActive && !m_nmiPrev)
        {
            m_nmiPend3 = true;
        }

        m_nmiPrev = m_nmiActive;
    }
}


} /* namespace ch6502 */