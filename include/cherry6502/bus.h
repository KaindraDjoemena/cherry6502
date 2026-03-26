#pragma once

#include <cstdint>
#include <vector>


namespace ch6502
{

class BusDevice;

class Bus
{
public:
    void connect(BusDevice* device);
    
    uint8_t read(uint16_t addr);
    
    void write(uint16_t addr, uint8_t data);

private:
    std::vector<BusDevice*> m_devices;
};


} /* namespace ch6502*/