#include "archive_writer.h"
#include "bit_writer.h"
#include "hamming15.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>

#include <filesystem>
#include <system_error>

const int kBufferSize = 1024;

static uint64_t GetFileSize(const std::string& file_path) {
    std::error_code err;
    auto size = std::filesystem::file_size(file_path, err);
    if (err) {
        throw std::runtime_error("Cannot open file: " + file_path);
    }
    
    return static_cast<uint64_t>(size);
}

void ArchiveWriter::EncodeFile(std::ifstream& file, BitWriter& writer, Hamming15& coder) {
    std::vector<char> buffer(kBufferSize);

    uint32_t bit_buffer = 0;    
    int bit_count = 0;

    while (file.read(buffer.data(), kBufferSize) || file.gcount() > 0) {
        int bytes_read = file.gcount();
        
        for (int i = 0; i < bytes_read; i++) {
            bit_buffer = (bit_buffer << 8) | static_cast<uint8_t>(buffer[i]);
            bit_count += 8;

            while (bit_count >= 11) {
                uint16_t block11 = (bit_buffer >> (bit_count - 11)) & 0x7FFu;
                bit_count -= 11;

                uint16_t block15 = coder.Encode11(block11);
                
                writer.WriteBits(block15, 15);
            }
        }
    }

    if (bit_count > 0) {
        uint16_t block11 = (bit_buffer << (11 - bit_count)) & 0x7FFu;
        
        uint16_t block15 = coder.Encode11(block11);
        writer.WriteBits(block15, 15);
    }
};

void ArchiveWriter::WriteFile(std::fstream& out, const std::string& file_path, Hamming15& coder) {
    uint64_t original_size = GetFileSize(file_path);

    std::string filename = std::filesystem::path(file_path).filename().string();
    
    uint16_t name_length = filename.size();
    out.write(reinterpret_cast<const char*>(&name_length), sizeof(name_length));

    out.write(filename.c_str(), name_length);

    out.write(reinterpret_cast<const char*>(&original_size), sizeof(original_size));

    std::ifstream file(file_path, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + file_path);
    }

    BitWriter writer;
    EncodeFile(file, writer, coder);
    file.close();

    const std::vector<uint8_t>& encoded_data = writer.GetData();
    uint64_t encoded_size = encoded_data.size();

    out.write(reinterpret_cast<const char*>(&encoded_size), sizeof(encoded_size));

    out.write(reinterpret_cast<const char*>(encoded_data.data()), encoded_size);
}

void ArchiveWriter::WriteArchive(const std::string& archive_name,
                                 const std::vector<std::string>& file_paths) {
    Hamming15 coder;

    std::fstream out(archive_name, std::ios::out | std::ios::binary);
    if (!out.is_open()) throw std::runtime_error("Cannot create archive: " + archive_name);

    // Магическая сигнатура
    out.write("HAF1", 4);

    // Количество файлов
    uint32_t file_count = file_paths.size();
    out.write(reinterpret_cast<const char*>(&file_count), sizeof(file_count));

    for (const std::string& file_path : file_paths) {
        WriteFile(out, file_path, coder);
    }

    out.close();
}
