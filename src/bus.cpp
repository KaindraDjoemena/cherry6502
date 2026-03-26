#include "cherry6502/bus.h"

#include "cherry6502/busDevice.h"


namespace ch6502
{


void Bus::connect(BusDevice* device)
{
    m_devices.push_back(device);
}

uint8_t Bus::read(uint16_t addr)
{
    for (auto device : m_devices)
    {
        if (addr >= device->memStart && addr <= device->memEnd)
        {
            return device->read(addr);
        }
    }
    return 0xFF;    // Open bus
}

void Bus::write(uint16_t addr, uint8_t data)
{
    for (auto device : m_devices)
    {
        if (addr >= device->memStart && addr <= device->memEnd)
        {
            device->write(addr, data);
            return;
        }
    }
}


} /* namespace ch6502 */