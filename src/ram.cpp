#include "cherry6502/ram.h"
#include "cherry6502/busDevice.h"


namespace ch6502
{

RAM::RAM(uint16_t start, uint16_t end)
: BusDevice(start, end)
{
    m_data.resize(end - start + 1, 0x00);
}

uint8_t RAM::read(uint16_t addr)
{
    return m_data[addr - memStart];
}

void RAM::write(uint16_t addr, uint8_t data)
{
    m_data[addr - memStart] = data;
}

} /* namespace ch6502 */