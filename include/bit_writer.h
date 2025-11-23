#ifndef BIT_WRITER_H
#define BIT_WRITER_H

#include <vector>
#include <cstdint>

class BitWriter {
private:
    std::vector<uint8_t> data;
    uint8_t current_byte = 0;
    int bit_count = 0;

public:
    void WriteBit(bool bit);
    void WriteBits(uint16_t value, int count);
    const std::vector<uint8_t>& GetData();
};

#endif