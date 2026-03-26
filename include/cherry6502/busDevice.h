#pragma once

#include <cstdint>


namespace ch6502
{


class BusDevice
{
public:
    uint16_t memStart;
    uint16_t memEnd;

    BusDevice(uint16_t start, uint16_t end)
    : memStart(start)
    , memEnd(end)
    {
    }

    BusDevice() = delete;

    virtual ~BusDevice() = default;
    
    virtual uint8_t read(uint16_t addr) = 0;

    virtual void write(uint16_t addr, uint8_t data) = 0;
    
};


} /* namespace 6502 */