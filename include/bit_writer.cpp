#include <vector>
#include <cstdint>

class BitWriter {
private:
    std::vector<uint8_t> data;
    uint8_t current_byte = 0;
    int bit_count = 0;

public:
    void WriteBit(bool bit) {
        current_byte = (current_byte << 1) | (bit ? 1 : 0);
        bit_count++;

        if (bit_count == 8) {
            data.push_back(current_byte);
            current_byte = 0;
            bit_count = 0;
        }
    }

    void WriteBits(uint16_t value, int count) {
        for (int i = count - 1; i >= 0; i--) {
            bool bit = (value >> i) & 1u;
            WriteBit(bit);
        }
    }

    const std::vector<uint8_t>& GetData() {
        if (bit_count > 0) {
            current_byte <<= (8 - bit_count);
            data.push_back(current_byte);
            bit_count = 0;
        }
        return data;
    }
};
