#include "hamming15.hpp"
#include <cstdint>

uint16_t Hamming15::Encode11(uint16_t data11) {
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

uint16_t Hamming15::Recover15(uint16_t code15, bool& corrected, bool& fatal_error) {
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

uint16_t Hamming15::Extract11(uint16_t code15) {
    uint16_t result = 0;
    for (int i = 0; i < 11; i++) {
        bool bit = GetBit(code15, kHammingActiveBits[i] - 1);
        AppendBit(code15, bit);
    }
    return result;
}