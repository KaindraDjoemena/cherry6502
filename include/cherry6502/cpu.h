#pragma once

#include "bus.h"

#include <cstdint>
#include <array>


namespace ch6502
{


class CPU
{
public:
    Bus& bus;

    CPU(Bus& b);
    
    CPU& operator=(const CPU&) = delete;
    
    CPU(const CPU&) = delete;

    void reset();

    void tick();

    void setA(uint8_t A)    { m_A = A; }
    void setX(uint8_t X)    { m_X = X; }
    void setY(uint8_t Y)    { m_Y = Y; }
    void setPC(uint16_t PC) { m_PC = PC; }
    void setSP(uint8_t SP)   { m_SP = SP; }
    void setP(uint8_t P)    { m_P = P; }
    void setIRQ(bool active)       { m_irqActive = active; }
    void setNMI(bool active)       { m_nmiActive = active; }
    void setCycles(uint8_t cycles) { m_cycles = cycles; }

    bool getNMI() const     { return m_nmiActive; }
    bool getNMIPrev() const { return m_nmiPrev; }
    bool getNMIPend() const { return m_nmiPend; }
    uint8_t getA() const    { return m_A; }
    uint8_t getX() const    { return m_X; }
    uint8_t getY() const    { return m_Y; }
    uint16_t getPC() const  { return m_PC; }
    uint8_t getSP() const   { return m_SP; }
    uint8_t getP() const    { return m_P; }
    uint8_t getFetched() const  { return m_fetched; }
    uint16_t getAddrAbs() const { return m_addrAbs; }
    uint8_t getCycles() const   { return m_cycles; }

private:
    enum Flags : uint8_t    // Processor Status Flags
    {
        C = (1 << 0),   // Carry Bit
        Z = (1 << 1),   // Zero
        I = (1 << 2),   // IRQ Disable
        D = (1 << 3),   // Decimal Mode
        B = (1 << 4),   // BRK Command
        _U = (1 << 5),  // Unused. Hard wired to 1 in hardware
        V = (1 << 6),   // Overflow
        N = (1 << 7)    // Negative
    };

    using opInstr   = void (CPU::*)();
    using addrSteps = void (CPU::*)();

    struct Instruction
    {
        opInstr op;                         // ALU operation
        std::array<addrSteps, 7> steps;     // Addressing steps
        uint8_t totalCycles;

        Instruction()
        : op(nullptr), totalCycles(0)
        {
            steps.fill(nullptr);
        }

        Instruction(opInstr op, std::initializer_list<addrSteps> s, uint8_t cycles) 
        : op(op)
        , totalCycles(cycles) 
        {
            steps.fill(nullptr);
            std::copy(s.begin(), s.end(), steps.begin());
        }
    };

private:

/*      INSTRUCTIONS    */
    Instruction m_currInstr;                // Currently operating instruction
    std::array<Instruction, 256> m_opLUT;   // Operation lookup table

/*      REGISTERS       */
    uint8_t m_A;            // Accumulator
    uint8_t m_X;            // X Register
    uint8_t m_Y;            // Y Register

    uint16_t m_PC;          // Program Counter
    uint8_t m_SP;           // Stack Pointer
    uint8_t m_P;            // Processor Status

    uint8_t m_fetched;      // Fetched byte
    uint16_t m_addrAbs;     // Address register
    uint8_t m_addrZP;       // ZP addres register
    uint8_t m_cycles;       // number of cycles
    bool m_branchTaken;     // branching check

/*      INTERRUPTS      */
    bool m_irqActive = false;
    bool m_nmiActive = false;
    bool m_nmiPrev = false;
    bool m_nmiPend = false;
    bool m_nmiPend2 = false;
    bool m_nmiPend3 = false;
    bool m_irqPend = false;
    Instruction m_irqSeq;
    Instruction m_nmiSeq;


/*      INSTRUCTION SET     */
    /*      LOAD        */
    void OP_LDA() 
    { 
        m_A = m_fetched; 
        setZNFlags(m_A); 
    }
    void OP_LDX()
    {
        m_X = m_fetched;
        setZNFlags(m_X);
    }
    void OP_LDY()
    {
        m_Y = m_fetched;
        setZNFlags(m_Y);
    }
    void OP_STA()
    {
        m_fetched = m_A;
    }
    void OP_STX()
    {
        m_fetched = m_X;
    }
    void OP_STY()
    {
        m_fetched = m_Y;
    }

    /*      TRANSFER        */
    void OP_TAX()
    {
        m_X = m_A;
        setZNFlags(m_X);
    }
    void OP_TXA()
    {
        m_A = m_X;
        setZNFlags(m_A);
    }
    void OP_TAY()
    {
        m_Y = m_A;
        setZNFlags(m_Y);
    }
    void OP_TYA()
    {
        m_A = m_Y;
        setZNFlags(m_A);
    }
    void OP_TSX()
    {
        m_X = m_SP;
        setZNFlags(m_X);
    }
    void OP_TXS()
    {
        m_SP = m_X;
    }

    /*      STACK       */
    void OP_PHA()
    {
        bus.write(0x0100 + m_SP, m_A);
        m_SP--;
    }
    void OP_PHP()
    {
        bus.write(0x0100 + m_SP, m_P | Flags::B | 0x20);
        m_SP--;
    }
    void OP_PLA()
    {
        m_A = bus.read(0x0100 + m_SP);
        setZNFlags(m_A);
    }
    void OP_PLP()
    {
        uint8_t read = bus.read(0x0100 + m_SP);
        m_P = (read & 0xEF) | 0x20; 
    }

    /*      SHIFT       */
    void OP_ASL_ACC()
    {
        if (m_A & 0x80)
        {
            m_P |= Flags::C;
        }
        else
        {
            m_P &= ~Flags::C;
        }
        
        m_A <<= 1;
        setZNFlags(m_A);
    }
    void OP_ASL()
    {
        if (m_fetched & 0x80)
        {
            m_P |= Flags::C;
        }
        else
        {
            m_P &= ~Flags::C;
        }
        
        m_fetched <<= 1;
        setZNFlags(m_fetched);
    }
    void OP_LSR_ACC()
    {
        if (m_A & 0x01)
        {
            m_P |= Flags::C;
        }
        else
        {
            m_P &= ~Flags::C;
        }

        m_A >>= 1;
        setZNFlags(m_A);
    }
    void OP_LSR()
    {
        if (m_fetched & 0x01)
        {
            m_P |= Flags::C;
        }
        else
        {
            m_P &= ~Flags::C;
        }

        m_fetched >>= 1;
        setZNFlags(m_fetched);
    }
    void OP_ROL_ACC()
    {
        uint8_t c = (m_P & Flags::C) ? 1 : 0;
        
        if (m_A & 0x80)
        {
            m_P |= Flags::C;
        }
        else
        {
            m_P &= ~Flags::C;
        }
        
        m_A = (m_A << 1) | c;
        setZNFlags(m_A);
    }
    void OP_ROL()
    {
        uint8_t c = (m_P & Flags::C) ? 0x01 : 0x00;
        m_P = (m_P & ~Flags::C) | (m_fetched >> 7);
        m_fetched = (m_fetched << 1) | c;
        setZNFlags(m_fetched);
    }
    void OP_ROR_ACC()
    {
        uint8_t c = (m_P & Flags::C) ? 0x80 : 0;
        
        if (m_A & 0x01)
        {
            m_P |= Flags::C;
        }
        else
        {
            m_P &= ~Flags::C;
        } 
        
        m_A = (m_A >> 1) | c;
        setZNFlags(m_A);
    }
    void OP_ROR()
    {
        uint8_t c = (m_P & Flags::C) ? 0x80 : 0x00;
        m_P = (m_P & ~Flags::C) | (m_fetched & 0x01);
        m_fetched = (m_fetched >> 1) | c;
        setZNFlags(m_fetched);
    }

    /*      LOGIC       */
    void OP_AND()
    {
        m_A &= m_fetched;
        setZNFlags(m_A);
    }
    void OP_BIT()
    {
        // Z flag is set if (A AND Memory) is zero
        if ((m_A & m_fetched) == 0)
        {
            m_P |= Flags::Z;
        }
        else
        {
            m_P &= ~Flags::Z;
        }
        
        // N flag is set to bit 7 of the memory value
        if (m_fetched & 0x80)
        {
            m_P |= Flags::N;
        }
        else
        {
            m_P &= ~Flags::N;
        }
        
        // V flag is set to bit 6 of the memory value
        if (m_fetched & 0x40)
        {
            m_P |= Flags::V;
        }
        else
        {
            m_P &= ~Flags::V;
        }
    }
    void OP_EOR()
    {
        m_A ^= m_fetched;
        setZNFlags(m_A);
    }
    void OP_ORA()
    {
        m_A |= m_fetched;
        setZNFlags(m_A);
    }

    /*      ARITHMETIC      */
    void OP_ADC() 
    {
        if (!(m_P & Flags::D))
        {
            // --- Standard Binary ADC (Your existing code) ---
            uint16_t sum = (uint16_t)m_A + (uint16_t)m_fetched + (uint16_t)(m_P & Flags::C ? 1 : 0);
            
            if (~((uint16_t)m_A ^ (uint16_t)m_fetched) & ((uint16_t)m_A ^ sum) & 0x0080)
            {
                m_P |= Flags::V;
            }
            else
            {
                m_P &= ~Flags::V;
            }

            if (sum > 0xFF) 
            {
                m_P |= Flags::C;
            }
            else
            {
                m_P &= ~Flags::C;
            }

            m_A = (uint8_t)(sum & 0xFF);
            setZNFlags(m_A);
        } 
        else {
            // --- Decimal Mode ADC (NMOS Logic) ---
            int carry = (m_P & Flags::C) ? 1 : 0;
            int al = (m_A & 0x0F) + (m_fetched & 0x0F) + carry;
            int ah = (m_A >> 4) + (m_fetched >> 4) + (al > 9 ? 1 : 0);

            // Calculate binary sum for V flag calculation
            uint16_t sum_bin = (uint16_t)m_A + (uint16_t)m_fetched + (uint16_t)carry;
            
            // V flag is set based on the binary addition result
            if (~((uint16_t)m_A ^ (uint16_t)m_fetched) & ((uint16_t)m_A ^ sum_bin) & 0x0080)
            {
                m_P |= Flags::V;
            }
            else
            {
                m_P &= ~Flags::V;
            }

            // Decimal adjustment for low nibble
            if (al > 9)
            {
                al += 6;
            }

            // N and Z flags are set based on the binary addition result (NMOS quirk)
            setZNFlags((uint8_t)(sum_bin & 0xFF));

            // Decimal adjustment for high nibble
            if (ah > 9)
            {
                ah += 6;
            }

            // Carry is set based on the high nibble result
            if (ah > 15)
            {
                m_P |= Flags::C;
            }
            else
            {
                m_P &= ~Flags::C;
            }

            m_A = ((ah << 4) | (al & 0x0F)) & 0xFF;
        }
    }
    void OP_SBC() 
    {
        if (!(m_P & Flags::D))
        {
            // --- Standard Binary SBC ---
            // Reuse ADC with bitwise inverted operand
            m_fetched = ~m_fetched;
            OP_ADC();
        } 
        else
        {
            // --- Decimal Mode SBC (NMOS Logic) ---
            // In SBC, Carry is "Not Borrow"
            int borrow = (m_P & Flags::C) ? 0 : 1;
            
            // Binary intermediate for V, N, Z flags
            uint16_t sub_bin = (uint16_t)m_A - (uint16_t)m_fetched - (uint16_t)borrow;
            
            // Overflow (V) calculation
            if (((uint16_t)m_A ^ (uint16_t)m_fetched) & ((uint16_t)m_A ^ sub_bin) & 0x0080)
            {
                m_P |= Flags::V;
            }
            else
            {
                m_P &= ~Flags::V;
            }

            // Decimal math
            int al = (m_A & 0x0F) - (m_fetched & 0x0F) - borrow;
            if (al < 0)
            {
                al -= 6;
            }

            int ah = (m_A >> 4) - (m_fetched >> 4) - (al < 0 ? 1 : 0);
            if (ah < 0)
            {
                ah -= 6;
            }

            // Carry is set if no borrow occurred
            if (sub_bin < 0x100)
            {
                m_P |= Flags::C;
            }
            else
            {
                m_P &= ~Flags::C;
            }

            // Update flags based on the binary result
            setZNFlags((uint8_t)(sub_bin & 0xFF));

            m_A = ((ah << 4) | (al & 0x0F)) & 0xFF;
        }
    }
    void OP_CMP()
    {
        uint16_t sub = (uint16_t)m_A - (uint16_t)m_fetched;
        if (m_A >= m_fetched)
        {
            m_P |= Flags::C;
        }
        else
        {
            m_P &= ~Flags::C;
        }

        setZNFlags((uint8_t)(sub & 0xFF));
    }
    void OP_CPX()
    {
        uint16_t sub = (uint16_t)m_X - (uint16_t)m_fetched;
        if (m_X >= m_fetched)
        {
            m_P |= Flags::C;
        }
        else
        {
            m_P &= ~Flags::C;
        }

        setZNFlags((uint8_t)(sub & 0xFF));
    }
    void OP_CPY()
    {
        uint16_t sub = (uint16_t)m_Y - (uint16_t)m_fetched;
        if (m_Y >= m_fetched)
        {
            m_P |= Flags::C;
        }
        else
        {
            m_P &= ~Flags::C;
        }

        setZNFlags((uint8_t)(sub & 0xFF));
    }

    /*      INCREMENT       */
    void OP_DEC()
    {
        m_fetched--;
        setZNFlags(m_fetched);
    }
    void OP_DEX()
    {
        m_X--;
        setZNFlags(m_X);
    }
    void OP_DEY()
    {
        m_Y--;
        setZNFlags(m_Y);
    }
    void OP_INC()
    {
        m_fetched++;
        setZNFlags(m_fetched);
    }
    void OP_INX()
    {
        m_X++;
        setZNFlags(m_X);
    }
    void OP_INY()
    {
        m_Y++;
        setZNFlags(m_Y);
    }

    /*      CONTROL     */
    void OP_BRK()
    {
        m_PC = m_addrAbs;
        m_P |= Flags::I;
    }
    void OP_JMP()
    {
        m_PC = m_addrAbs;
    }
    void OP_JSR()
    {
        m_PC = m_addrAbs;
    }
    void OP_RTI()
    {

    }
    void OP_RTS()
    {
        m_PC++;
    }

    /*      FLAGS       */
    void OP_CLC()
    {
        m_P &= ~Flags::C;
    }
    void OP_SEC()
    {
        m_P |=  Flags::C;
    }
    void OP_CLI()
    {
        m_P &= ~Flags::I;
    }
    void OP_SEI()
    {
        m_P |=  Flags::I;
    }
    void OP_CLV()
    {
        m_P &= ~Flags::V;
    }
    void OP_CLD()
    {
        m_P &= ~Flags::D;
    }
    void OP_SED()
    {
        m_P |=  Flags::D;
    }

    /*      BRANCH      */
    void OP_BCC()
    {
        m_branchTaken = !(m_P & Flags::C);
    }
    void OP_BCS()
    {
        m_branchTaken =  (m_P & Flags::C);
    }
    void OP_BEQ()
    {
        m_branchTaken =  (m_P & Flags::Z);
    }
    void OP_BMI()
    {
        m_branchTaken =  (m_P & Flags::N);
    }
    void OP_BNE()
    {
        m_branchTaken = !(m_P & Flags::Z);
    }
    void OP_BPL()
    {
        m_branchTaken = !(m_P & Flags::N);
    }
    void OP_BVC()
    {
        m_branchTaken = !(m_P & Flags::V);
    }
    void OP_BVS()
    {
        m_branchTaken =  (m_P & Flags::V);
    }

    /*      NOP     */
    void OP_NOP()
    {
    }

/*      ADDRESSING MODES        */
/*
        PREFIXES
    fetch*          reads bus, advances the Program Counter
    read*           bus read from address register
    write*          bus write
    calc*           changes address register
    push*           stack write, decrements the Stack Pointer
    pull*           stack read, increments the Stack Pointer, updates registers
    dummy*          dummy read/writes for more accurate cycles
    implied*        dummy cycle for implied instructions

        SUFFIXES
    *AndEx          does an operation and executes the operation
    *Lo/Hi          operates on the low/high byte of an address
    *ZP             Zero Page operations
    *Ptr            indirect pointer operations (JMP indirect)

*/    

    void fetchAddrLo();
    
    void fetchAddrHi();
    
    void fetchAndDiscard();

    void fetchAddrHiAndJMP();

    void fetchAddrZP();
    
    void fetchAddrZPLo();

    void fetchAddrZPHi();
    
    void fetchImmAndEx();

    void fetchVectorLo();

    void fetchVectorHi();
    
    void fetchPtrHiAndJMP();
    
    void fetchVectorLoNMI();

    void fetchVectorHiNMI();


    void readAddrAndEx();
    
    void readOffAddrXAndEx();

    void readOffAddrYAndEx();
    
    void readAddr();

    void readPtrLo();


    void writeAddrAndEx();

    void writeAddr();


    void calcAbsX();

    void calcAbsY();
    
    void calcZPX();

    void calcIndirectZPY();
    
    void calcZPXAddr();

    void calcZPYAddr();


    void pushPCHi();

    void pushPCLo();

    void pushPBRK();

    void pushPIRQ();

    void pushPNMI();
    
    
    void pullA();

    void pullP();

    void pullPCLo();

    void pullPCHi();


    void dummyRead();

    void dummyReadAndEx();

    void dummyReadStack();

    void pullAndEx();


    void incPC();

    void checkBranch();

    void branchTaken();

    void branchFixHi();


    // void dummyRead();

/*      HELPERS     */
    void setZNFlags(uint8_t val)
    {
        if (val == 0)
        {
            m_P |= Flags::Z;
        }
        else
        {
            m_P &= ~Flags::Z;
        }

        if (val & 0x80)
        {
            m_P |= Flags::N;
        }
        else
        {
            m_P &= ~Flags::N;
        }
    }
};

} /* namespace ch6502 */