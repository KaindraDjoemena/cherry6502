#include "cherry6502/cpu.h"
#include "cherry6502/bus.h"
#include "cherry6502/ram.h"

#include <fstream>
#include <vector>
#include <iomanip>

using namespace ch6502;

struct Fixture
{
    Bus bus;
    RAM ram;
    CPU cpu;

    Fixture()
    : ram(0x0000, 0xFFFF)
    , cpu(bus)
    {
        bus.connect(&ram);
    }
};

bool load_binary(Fixture& f, const std::string& path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open())
    {
        printf("Failed to load %s\n", path.c_str());
        return false;
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<char> buffer(size);
    if (file.read(buffer.data(), size))
    {
        for (size_t i = 0; i < buffer.size(); ++i)
        {
            f.ram.write(static_cast<uint16_t>(i), static_cast<uint8_t>(buffer[i]));
        }
        return true;
    }
    return false;
}

int main()
{
    Fixture f;

    std::string filename = "tests/data/6502_65C02_functional_tests/bin_files/6502_functional_test.bin";
    if (!load_binary(f, filename))
    {
        return 1;
    }

    f.cpu.reset();
    f.cpu.setPC(0x0400);

    uint16_t lastPC = 0;
    uint64_t totalCycles = 0;

    while (true)
    {
        f.cpu.tick();
        totalCycles++;

        if (f.cpu.getCycles() == 0)
        {
            uint16_t currentPC = f.cpu.getPC();

            if (currentPC == lastPC)
            {
                if (currentPC == 0x3469)
                {
                    printf("Success\n");
                } else
                {
                    printf("Failed at PC: $%02X\n", currentPC);
                }
                break;
            }
            lastPC = currentPC;
        }

        if (totalCycles % 5000000 == 0)
        {
            printf("Cycles: %i | Current PC: $%02X\n", (int)totalCycles, f.cpu.getPC());
        }
    }

    return 0;
}