#pragma once
#include <cstdint>

class Hamming15 {
private:
    const int kHammingActiveBits[11] = {3,5,6,7,9,10,11,12,13,14,15};

    bool GetBit(uint16_t value, int pos) {
        return (value >> pos)&  1u;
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
    uint16_t Encode11(uint16_t data11) {
        uint16_t code = 0;

        for (int i = 0; i < 11; i++) {
            if (GetBit(data11, 10 - i)) {
                SetBit(code, kHammingActiveBits[i] - 1);
            }
        }

        int parity_pos = 1;
        for (int i = 0; i < 4; i++) {
            bool parity = ComputeParity(code, parity_pos);
            if (parity) SetBit(code, parity_pos-1);
            parity_pos *= 2;
        }

        return code;
    }

    uint16_t Recover15(uint16_t code15, bool& corrected, bool& fatal_error) {
        corrected = false;
        fatal_error = false;

        int syndrome = 0;
        int parity_pos = 1;
        for (int i = 0; i < 4; i++) {
            bool parity = ComputeParity(code15, parity_pos);
            if (parity) syndrome |= parity_pos;
            parity_pos *= 2;
        }

        if (syndrome == 0) return code15;
        if (syndrome < 1 || syndrome > 15) {
            fatal_error = true;
            return code15;
        }

        InvertBit(code15, syndrome-1);
        corrected = true;
        return code15;
    }

    uint16_t Extract11(uint16_t code15) {
        uint16_t result = 0;
        for (int i = 0; i < 11; i++) {
            bool bit = GetBit(code15, kHammingActiveBits[i] - 1);
            AppendBit(code15, bit);
        }
        return result;
    }
};
