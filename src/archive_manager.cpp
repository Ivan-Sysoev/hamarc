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

static void IncreaseFileCount(std::fstream& archive, uint32_t count) {
    uint32_t file_count;
    
    archive.seekg(4, std::ios::beg);
    archive.read(reinterpret_cast<char*>(&file_count), sizeof(file_count));
    file_count += count;
    
    archive.seekp(4, std::ios::beg);
    archive.write(reinterpret_cast<const char*>(&file_count), sizeof(file_count));
}

void ArchiveManager::AppendFile(const std::string& archive_path,
                               const std::string& file_path) {
    std::fstream archive(archive_path, std::ios::in | std::ios::out | std::ios::binary | std::ios::app);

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

// ============================================================================
// ConcatenateArchives — объединить два архива
// ============================================================================
void ArchiveManager::ConcatenateArchives(const std::string& archive1,
                                        const std::string& archive2,
                                        const std::string& output)
{
    std::vector<std::string> combined_files;

    // Читаем файлы из первого архива
    auto files1 = ListFiles(archive1);
    for (const auto& filename : files1) {
        combined_files.push_back(filename);
    }

    // Читаем файлы из второго архива
    auto files2 = ListFiles(archive2);
    for (const auto& filename : files2) {
        // Проверяем дублирование
        bool duplicate = false;
        for (const auto& existing : combined_files) {
            if (existing == filename) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            combined_files.push_back(filename);
        }
    }

    // Создаём объединённый архив
    ArchiveWriter writer;
    writer.WriteArchive(output, combined_files);

    std::cout << "Archives concatenated: " << archive1 << " + " << archive2 
              << " -> " << output << std::endl;
}