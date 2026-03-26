#include "cherry6502/cpu.h"
#include "cherry6502/bus.h"
#include "cherry6502/busDevice.h"
#include "cherry6502/ram.h"

#include <fstream>
#include <vector>
#include <iomanip>

using namespace ch6502;

class InterruptTestBus : public BusDevice
{
public:
    InterruptTestBus(CPU& cpu)
    : BusDevice(0xBFFC, 0xBFFC)
    , m_cpu(cpu)
    , m_portVal(0x00)
    {
    }

    uint8_t read(uint16_t addr) override
    {
        if (addr == 0xBFFC)
        {
            return m_portVal;
        }

        return 0;
    }

    void write(uint16_t addr, uint8_t val) override
    {
        printf("ITB::WRITE addr=$%04X val=$%02X IRQ=%d NMI=%d\n", addr, val, (val & 0x01), (val & 0x02));

        if (addr == 0xBFFC)
        {
            m_portVal = val;
            m_cpu.setIRQ(val & 0x01);
            m_cpu.setNMI(val & 0x02);
        }
    }

private:
    CPU& m_cpu;
    uint8_t m_portVal;
};

struct Fixture {
    Bus bus;
    RAM ram;
    CPU cpu;
    InterruptTestBus testHardware;

    Fixture()
    : ram(0x0000, 0xFFFF)
    , cpu(bus)
    , testHardware(cpu)
    {
        bus.connect(&testHardware);
        bus.connect(&ram);
    }
};

bool load_binary(Fixture& f, const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return false;

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(size);
    file.read(reinterpret_cast<char*>(buffer.data()), size);

    if (size == 0x10000)
    {
        for (int i = 0; i < 0x10000; i++)
            f.ram.write(i, buffer[i]);
    } else
    {
        uint16_t target_start = 0x10000 - size; 
        for (size_t i = 0; i < buffer.size(); ++i) {
            f.ram.write(static_cast<uint16_t>(target_start + i), buffer[i]);
        }
    }

    return true;
}

int main() {
    Fixture f;

    std::string filename = "tests/data/6502_65C02_functional_tests/6502_interrupt_test.bin";
    if (!load_binary(f, filename))
    {
        printf("Failed to load %s\n", filename.c_str());
        return 1;
    }

    printf("NMI  vector: $%02X%02X\n", f.ram.read(0xFFFB), f.ram.read(0xFFFA));
    printf("RESET vector: $%02X%02X\n", f.ram.read(0xFFFD), f.ram.read(0xFFFC));
    printf("IRQ  vector: $%02X%02X\n", f.ram.read(0xFFFF), f.ram.read(0xFFFE));
    printf("I_src ($0302): $%02X\n", f.ram.read(0x0302));

    f.cpu.reset(); 
    f.cpu.setPC(0x0400);

    uint16_t lastPC = 0;
    uint64_t totalCycles = 0;

    while (true) {
        f.cpu.tick();
        totalCycles++;

        if (f.cpu.getCycles() == 0)
        {
            uint16_t currentPC = f.cpu.getPC();

            if (currentPC >= 0x0739 && currentPC <= 0x0750)
            {
                printf("  PC=$%04X A=$%02X\n", currentPC, f.cpu.getA());
            }

            if (currentPC == lastPC)
            {
                printf("Stuck at $%04X, opcode=$%02X\n", currentPC, f.ram.read(currentPC));
                printf("A=$%02X X=$%02X Y=$%02X SP=$%02X P=$%02X\n",
                    f.cpu.getA(), f.cpu.getX(), f.cpu.getY(), 
                    f.cpu.getSP(), f.cpu.getP());
                printf("I_src=$%02X\n", f.ram.read(0x0302));

                if (currentPC == 0x06F5)
                {
                    printf("Success\n");
                }
                else
                {
                    printf("Failed at PC: $%02X\n", currentPC);
                }
                break;
            }
            lastPC = currentPC;
        }

        if (totalCycles > 5000000)
        {
            printf("Timeout\n");
            break;
        }
    }

    return 0;
}