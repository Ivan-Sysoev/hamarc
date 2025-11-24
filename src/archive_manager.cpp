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
#include <filesystem>

static bool FileInfo(std::ifstream& in, std::vector<std::string>& filenames) {
    uint16_t name_length;
    in.read(reinterpret_cast<char*>(&name_length), sizeof(name_length));
    if (in.gcount() != sizeof(name_length)) return false;
    
    std::string filename(name_length, '\0');
    in.read(filename.data(), name_length);
    if (in.gcount() != name_length) return false;
    
    uint64_t original_size;
    in.read(reinterpret_cast<char*>(&original_size), sizeof(original_size));
    if (in.gcount() != sizeof(original_size)) return false;
    
    uint64_t encoded_size;
    in.read(reinterpret_cast<char*>(&encoded_size), sizeof(encoded_size));
    if (in.gcount() != sizeof(encoded_size)) return false;

    // Пропускаем данные самого файла
    std::vector<char> buffer(encoded_size);
    in.read(buffer.data(), encoded_size);
    if (in.gcount() != static_cast<int>(encoded_size)) return false;
    
    filenames.push_back(filename);
    return true;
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

static void IncreaseFileCount(std::fstream& archive, int count) {
    uint32_t file_count;

    archive.seekg(4, std::ios::beg);
    archive.read(reinterpret_cast<char*>(&file_count), sizeof(file_count));
    
    if (file_count + count < 0) {
        throw std::runtime_error("Too many files to extract");
    }
    file_count = static_cast<uint32_t>(file_count + count);
    
    archive.seekp(4, std::ios::beg);
    archive.write(reinterpret_cast<const char*>(&file_count), sizeof(file_count));
}

void ArchiveManager::AppendFile(const std::string& archive_path,
                               const std::string& file_path) {
    std::fstream archive(archive_path, std::ios::in
                                     | std::ios::out
                                     | std::ios::binary
                                     | std::ios::app);
    ArchiveWriter writer;
    Hamming15 coder;
    
    writer.WriteFile(archive, file_path, coder);

    IncreaseFileCount(archive, 1);
    archive.close();
}

// ============================================================================
// DeleteFile — удалить файл из архива
// ============================================================================
void ArchiveManager::DeleteFile(const std::string& archive_name,
                               const std::string& file_name) {
    // Читаем список файлов в архиве
    std::vector<std::string> files = ListFiles(archive_name);
    std::vector<std::string> remaining_files;

    // Найдём и пропустим файл для удаления
    bool found = false;
    std::ifstream in(archive_name, std::ios::binary);
    char magic[4];
    in.read(magic, 4);
    
    uint32_t file_count;
    in.read(reinterpret_cast<char*>(&file_count), sizeof(file_count));

    std::vector<std::string> temp_paths;
    std::vector<std::vector<uint8_t>> temp_data;

    for (uint32_t i = 0; i < file_count; i++) {
        uint16_t name_length;
        in.read(reinterpret_cast<char*>(&name_length), sizeof(name_length));
        
        std::string filename(name_length, '\0');
        in.read(filename.data(), name_length);

        uint64_t original_size;
        in.read(reinterpret_cast<char*>(&original_size), sizeof(original_size));

        uint64_t encoded_size;
        in.read(reinterpret_cast<char*>(&encoded_size), sizeof(encoded_size));

        std::vector<uint8_t> data(encoded_size);
        in.read(reinterpret_cast<char*>(data.data()), encoded_size);

        // Если это не удаляемый файл, сохраняем его
        if (filename != file_name) {
            temp_paths.push_back(filename);
            temp_data.push_back(data);
            remaining_files.push_back(filename);
        } else {
            found = true;
        }
    }
    in.close();

    if (!found) {
        throw std::runtime_error("File not found in archive: " + file_name);
    }

    // Если осталось 0 файлов, создаём пустой архив
    if (remaining_files.empty()) {
        std::ofstream out(archive_name, std::ios::binary);
        out.write("HAF1", 4);
        uint32_t zero_count = 0;
        out.write(reinterpret_cast<const char*>(&zero_count), sizeof(zero_count));
        out.close();
    } else {
        // Создаём новый архив без удалённого файла
        ArchiveWriter writer;
        writer.WriteArchive(archive_name, remaining_files);
    }

    std::cout << "File deleted from archive: " << file_name << std::endl;
}

void ArchiveManager::ConcatenateArchives(const std::string& archive1_name,
                                         const std::string& archive2_name,
                                         const std::string& output_name) {
    std::ifstream archive1(archive1_name, std::ios::binary);
    std::ifstream archive2(archive2_name, std::ios::binary);

    if (!archive1.is_open() || !archive2.is_open()) {
        throw std::runtime_error("Cannot open archive files for concatenation");
    }

    std::ofstream merged(output_name, std::ios::binary);
    if (!merged.is_open()) {
        throw std::runtime_error("Cannot create merged archive file");
    }

    char magic[4];
    archive1.read(magic, 4);
    merged.write(magic, 4);

    uint32_t file_count1;
    archive1.read(reinterpret_cast<char*>(&file_count1), sizeof(file_count1));

    uint32_t file_count2;
    archive2.read(reinterpret_cast<char*>(&file_count2), sizeof(file_count2));
    
    uint32_t total_count = file_count1 + file_count2;
    merged.write(reinterpret_cast<const char*>(&total_count), sizeof(total_count));


    archive1.seekg(4 + sizeof(uint32_t), std::ios::beg);
    merged << archive1.rdbuf();

    archive2.seekg(4 + sizeof(uint32_t), std::ios::beg);
    merged << archive2.rdbuf();

    archive1.close();
    archive2.close();
    merged.close();

    std::cout << "Archives merged into: " << output_name << std::endl;
}