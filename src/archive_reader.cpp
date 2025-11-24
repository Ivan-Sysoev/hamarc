#include "archive_reader.h"
#include "bit_reader.h"
#include "hamming15.hpp"

#include <fstream>
#include <vector>
#include <iostream>
#include <stdexcept>
#include <cstring>

const int kBufferSize = 1024;

void ArchiveReader::DecodeAndWriteFile(std::ifstream& in, Hamming15& hamming,
                                       std::ofstream& out, uint64_t encoded_size) {
    std::vector<uint8_t> all_encoded_data;
    all_encoded_data.reserve(encoded_size);
    
    std::vector<uint8_t> in_buffer(kBufferSize);
    uint64_t bytes_read = 0;
    
    while (bytes_read < encoded_size) {
        int read_size = std::min(static_cast<int>(encoded_size - bytes_read), kBufferSize);
        in.read(reinterpret_cast<char*>(in_buffer.data()), read_size);
        
        int actual_read = in.gcount();
        if (actual_read <= 0) break;
        
        bytes_read += actual_read;
        all_encoded_data.insert(all_encoded_data.end(), in_buffer.begin(), in_buffer.begin() + actual_read);
    }
    
    std::vector<uint8_t> out_buffer;
    out_buffer.reserve(kBufferSize);
    
    uint64_t bytes_written = 0;
    uint32_t bit_buffer = 0;
    int bit_count = 0;
    
    BitReader reader(all_encoded_data.data(), all_encoded_data.size());
    uint16_t block15;
    
    while (reader.ReadBits(block15, 15)) {
        bool corrected = false;
        bool fatal_error = false;
        
        uint16_t fixed15 = hamming.Recover15(block15, corrected, fatal_error);

        if (fatal_error) {
            throw std::runtime_error("Fatal Hamming error");
        }

        uint16_t block11 = hamming.Extract11(fixed15);
        
        bit_buffer = (bit_buffer << 11) | block11;
        bit_count += 11;

        while (bit_count >= 8) {
            uint8_t byte = (bit_buffer >> (bit_count - 8)) & 0xFFu;
            bit_count -= 8;
            
            if (bytes_written < original_size) {
                out_buffer.push_back(byte);
                bytes_written++;
                
                if (out_buffer.size() >= kBufferSize) {
                    out.write(reinterpret_cast<const char*>(out_buffer.data()), out_buffer.size());
                    out_buffer.clear();
                }
            }
        }
    }
    
    if (!out_buffer.empty()) {
        out.write(reinterpret_cast<const char*>(out_buffer.data()), out_buffer.size());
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

    this->filename = filename;
    this->original_size = original_size;
    this->encoded_size = encoded_size;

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

    if (in.gcount() != 4 || std::memcmp(magic, "HAF1", 4) != 0) {
        throw std::runtime_error("Invalid archive format");
    }

    uint32_t file_count;
    in.read(reinterpret_cast<char*>(&file_count), sizeof(file_count));
    if (in.gcount() != sizeof(file_count)) {
        throw std::runtime_error("Cannot read file count from archive");
    }

    for (uint32_t i = 0; i < file_count; i++) {
        if (ReadFile(in)) {
            throw std::runtime_error("Cannot read data from archive");
        }

        std::ofstream out(filename, std::ios::binary);
        if (!out.is_open()) {
            throw std::runtime_error("Cannot create output file: " + filename);
        }

        DecodeAndWriteFile(in, hamming, out, encoded_size);
        out.close();
    }

    in.close();
}
