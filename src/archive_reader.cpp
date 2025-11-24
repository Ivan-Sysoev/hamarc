#include "archive_reader.h"
#include "bit_reader.h"
#include "hamming15.hpp"

#include <fstream>
#include <vector>
#include <iostream>
#include <stdexcept>

void ArchiveReader::DecodeAndWriteFile(BitReader& reader, Hamming15& hamming,
                                       std::ofstream& out, uint64_t encoded_size) {
    uint64_t bits_total = encoded_size * 8;
    uint64_t bits_processed = 0;

    uint32_t bit_buffer = 0;
    int bit_count = 0;

    while (bits_total - bits_processed >= 15) {
        uint16_t block15;
        if (!reader.ReadBits(block15, 15)) break;
        bits_processed += 15;

        bool corrected = false;
        bool fatal_error = false;
        uint16_t fixed15 = hamming.Recover15(block15, corrected, fatal_error);

        if (fatal_error) {
            throw std::runtime_error("Fatal Hamming error");
        }

        if (corrected) {
            std::cout << "Corrected 1-bit error in block at bits " 
                        << bits_processed - 15 << "-" << bits_processed << std::endl;
        }

        uint16_t block11 = hamming.Extract11(fixed15);

        bit_buffer = (bit_buffer << 11) | block11;
        bit_count += 11;

        while (bit_count >= 8) {
            uint8_t byte = (bit_buffer >> (bit_count - 8)) & 0xFFu;
            bit_count -= 8;
            
            out.write(reinterpret_cast<const char*>(&byte), 1);
        }
    }
}

bool ArchiveReader::ReadFile(std::ifstream& file) {
    uint16_t name_length;
    file.read(reinterpret_cast<char*>(&name_length), sizeof(name_length));
    if (file.gcount() != sizeof(name_length)) return 1;
    
    std::string filename(name_length, '\0');
    file.read(filename.data(), name_length);
    if (file.gcount() != static_cast<int>(name_length)) return 1;
    
    uint64_t original_size;
    file.read(reinterpret_cast<char*>(&original_size), sizeof(original_size));
    if (file.gcount() != sizeof(original_size)) return 1;
    
    uint64_t encoded_size;
    file.read(reinterpret_cast<char*>(&encoded_size), sizeof(encoded_size));
    if (file.gcount() != sizeof(encoded_size)) return 1;
    
    std::vector<uint8_t> data(encoded_size);
    file.read(reinterpret_cast<char*>(data.data()), encoded_size);
    if (file.gcount() != static_cast<int>(encoded_size)) return 1;

    this->filename = filename;
    this->original_size = original_size;
    this->encoded_size = encoded_size;
    this->data = data;

    return 0;
}

void ArchiveReader::Extract(const std::string& archive_name) {
    Hamming15 hamming;

    std::ifstream in(archive_name, std::ios::binary);
    if (!in.is_open()) {
        throw std::runtime_error("Cannot open archive: " + archive_name);
    }

    char magic[4];
    in.read(magic, 4);

    if (in.gcount() != 4 || std::strcmp(magic, "HAF1") != 0) {
        throw std::runtime_error("Invalid archive format");
    }

    uint32_t file_count;
    in.read(reinterpret_cast<char*>(&file_count), sizeof(file_count));
    if (in.gcount() != sizeof(file_count)) {
        throw std::runtime_error("Cannot read file count from archive");
    }

    for (uint32_t i = 0; i < file_count; i++) {
        if (!ReadFile(in)) {
            throw std::runtime_error("Cannot read data from archive");
        }

        BitReader reader(data);
        std::ofstream out(filename, std::ios::binary);
        if (!out.is_open()) {
            throw std::runtime_error("Cannot create output file: " + filename);
        }

        DecodeAndWriteFile(reader, hamming, out, encoded_size);
        out.close();
    }

    in.close();
    std::cout << "Archive extracted successfully!" << std::endl;
}
