#ifndef BIT_READER_H
#define BIT_READER_H

#include <cstdint>

class BitReader {
private:
    const uint8_t* data;
    int size;
    int byte_pos = 0;
    int bit_pos = 7;
    
public:
    BitReader(const uint8_t* data_ptr, int size_bytes)
        : data(data_ptr), size(size_bytes) {}

    bool ReadBit(bool& bit);
    bool ReadBits(uint16_t& value, int count);
};

#endif