#ifndef HAMMING15_H
#define HAMMING15_H

#include <cstdint>

class Hamming15 {
private:
    const int kHammingActiveBits[11] = {3,5,6,7,9,10,11,12,13,14,15};

    bool GetBit(uint16_t value, int pos) {
        return (value >> pos) & 1u;
    }

    void SetBit(uint16_t& value, int pos) {
        value |= (1u << pos);
    }

    void InvertBit(uint16_t& code15, int pos) {
        code15 ^= (1u << pos);
    }
    
    void AppendBit(uint16_t& code, bool bit) {
        code <<= 1;
        if (bit) SetBit(code, 0);
    }

    bool ComputeParity(uint16_t code, int mask) {
        bool parity = false;
        for (int pos = 1; pos <= 15; pos++) {
            if (pos & mask) {
                if (GetBit(code, pos-1)) parity = !parity;
            }
        }
        return parity;
    }

public:
    uint16_t Encode11(uint16_t data11);
    
    uint16_t Recover15(uint16_t code15, bool& corrected, bool& fatal_error);
    uint16_t Extract11(uint16_t code15);
};

#endif