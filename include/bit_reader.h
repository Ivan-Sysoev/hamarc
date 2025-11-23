#ifndef BIT_READER_H
#define BIT_READER_H

#include <vector>
#include <cstdint>

class BitReader {
private:
    const std::vector<uint8_t>& data;
    int byte_pos = 0;
    int bit_pos = 7;
    
public:
    BitReader(const std::vector<uint8_t>& data_ref)
        : data(data_ref) {}

    bool ReadBit(bool& bit);
    bool ReadBits(uint16_t& value, int count);
};

#endif