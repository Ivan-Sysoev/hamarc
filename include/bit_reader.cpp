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

    bool ReadBit(bool& bit) {
        if (byte_pos >= data.size()) return false;

        bit = (data[byte_pos] >> bit_pos) & 1u;

        bit_pos--;
        if (bit_pos < 0) {
            bit_pos = 7;
            byte_pos++;
        }
        return true;
    }

    bool ReadBits(uint16_t& value, int count) {
        value = 0;
        bool bit;

        for (int i = 0; i < count; i++) {
            if (!ReadBit(bit)) return false;
            value = (value << 1) | bit;
        }
        return true;
    }
};
