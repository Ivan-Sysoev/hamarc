#include "archive_manager.h"
#include "archive_writer.h"
#include "archive_reader.h"
#include "bit_reader.h"
#include "bit_writer.h"
#include "hamming15.hpp"

#include <fstream>
#include <vector>
#include <iostream>
#include <stdexcept>
#include <cstring>

static bool FileInfo(std::ifstream& in, std::vector<std::string>& filenames) {
    uint16_t name_length;
    in.read(reinterpret_cast<char*>(&name_length), sizeof(name_length));
    if (in.gcount() != sizeof(name_length)) return 1;
    
    std::string filename(name_length, '\0');
    in.read(filename.data(), name_length);
    if (in.gcount() != name_length) return 1;
    
    uint64_t encoded_size;
    in.read(reinterpret_cast<char*>(&encoded_size), sizeof(encoded_size));
    if (in.gcount() != sizeof(encoded_size)) return 1;

    // Пропускаем данные самого файла
    in.seekg(encoded_size, std::ios::cur);
    
    filenames.push_back(filename);
    return 0;
}

std::vector<std::string> ArchiveManager::ListFiles(const std::string& archive_name) {
    std::vector<std::string> filenames;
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
        if (!FileInfo(in, filenames)) {
            throw std::runtime_error("Cannot read metadata from archive");
        }
    }

    in.close();
    return filenames;
}

void ArchiveManager::AppendFile(const std::string& archive_path,
                               const std::string& file_path) {
    std::ofstream out(archive_path, std::ios::binary | std::ios::app);

    ArchiveWriter writer;
    Hamming15 coder;
    
    writer.WriteFile(out, file_path, coder);
    out.close();
}
