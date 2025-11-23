#ifndef ARCHIVE_READER_H
#define ARCHIVE_READER_H

#include "bit_reader.h"
#include "hamming15.hpp"
#include <string>
#include <vector>

class ArchiveReader {
private:
    std::string filename;
    uint64_t original_size = 0;
    uint64_t encoded_size = 0;
    std::vector<uint8_t> data;
public:
    void DecodeFile(BitReader& reader, Hamming15& hamming, std::ofstream& out,
                    uint64_t encoded_size, uint64_t original_size);
    bool ReadFile(std::ifstream& file);
    void Extract(const std::string& archive_name);
};

#endif