#pragma once

#include "busDevice.h"

#include <vector>


namespace ch6502
{


class RAM : public BusDevice
{
public:
    RAM(uint16_t start, uint16_t end);

    uint8_t read(uint16_t addr) override;

    void write(uint16_t addr, uint8_t data) override;

private:
    std::vector<uint8_t> m_data;
};


} /* namespace 6502 */