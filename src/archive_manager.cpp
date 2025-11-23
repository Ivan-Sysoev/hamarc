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

// ============================================================================
// ListFiles — получить список файлов в архиве
// ============================================================================
std::vector<ArchiveManager::FileInfo> ArchiveManager::ListFiles(const std::string& archive_name) {
    std::vector<FileInfo> result;
    std::ifstream in(archive_name, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Cannot open archive: " + archive_name);
    }

    // Проверяем магическую сигнатуру
    char magic[4];
    in.read(magic, 4);
    if (in.gcount() != 4 || magic[0] != 'H' || magic[1] != 'A' || 
        magic[2] != 'F' || magic[3] != '1') {
        throw std::runtime_error("Invalid archive format (bad magic)");
    }

    // Читаем количество файлов
    uint32_t file_count;
    in.read(reinterpret_cast<char*>(&file_count), sizeof(file_count));
    if (in.gcount() != sizeof(file_count)) {
        throw std::runtime_error("Cannot read file count from archive");
    }

    // Читаем информацию о каждом файле
    for (uint32_t i = 0; i < file_count; i++) {
        // Читаем длину имени файла
        uint16_t name_length;
        in.read(reinterpret_cast<char*>(&name_length), sizeof(name_length));
        if (in.gcount() != sizeof(name_length)) {
            throw std::runtime_error("Cannot read filename length");
        }

        // Читаем имя файла
        std::string filename(name_length, '\0');
        in.read(filename.data(), name_length);
        if (in.gcount() != static_cast<int>(name_length)) {
            throw std::runtime_error("Cannot read filename");
        }

        // Читаем размер исходных данных
        uint64_t original_size;
        in.read(reinterpret_cast<char*>(&original_size), sizeof(original_size));
        if (in.gcount() != sizeof(original_size)) {
            throw std::runtime_error("Cannot read original size");
        }

        // Читаем размер закодированных данных
        uint64_t encoded_size;
        in.read(reinterpret_cast<char*>(&encoded_size), sizeof(encoded_size));
        if (in.gcount() != sizeof(encoded_size)) {
            throw std::runtime_error("Cannot read encoded size");
        }

        // Пропускаем данные (нас интересуют только метаданные)
        in.seekg(encoded_size, std::ios::cur);

        result.push_back({filename, original_size, encoded_size});
    }

    in.close();
    return result;
}

// ============================================================================
// AppendFile — добавить файл в существующий архив
// ============================================================================
void ArchiveManager::AppendFile(const std::string& archive_name,
                               const std::string& file_path)
{
    // Читаем существующий архив
    std::vector<FileInfo> existing_files = ListFiles(archive_name);
    std::vector<std::string> existing_paths;
    std::vector<std::vector<uint8_t>> existing_data;

    // Извлекаем данные из существующего архива
    std::ifstream in(archive_name, std::ios::binary);
    char magic[4];
    in.read(magic, 4);
    
    uint32_t file_count;
    in.read(reinterpret_cast<char*>(&file_count), sizeof(file_count));

    for (uint32_t i = 0; i < file_count; i++) {
        uint16_t name_length;
        in.read(reinterpret_cast<char*>(&name_length), sizeof(name_length));
        
        std::string filename(name_length, '\0');
        in.read(filename.data(), name_length);
        existing_paths.push_back(filename);

        uint64_t original_size;
        in.read(reinterpret_cast<char*>(&original_size), sizeof(original_size));

        uint64_t encoded_size;
        in.read(reinterpret_cast<char*>(&encoded_size), sizeof(encoded_size));

        std::vector<uint8_t> data(encoded_size);
        in.read(reinterpret_cast<char*>(data.data()), encoded_size);
        existing_data.push_back(data);
    }
    in.close();

    // Добавляем новый файл к списку
    existing_paths.push_back(file_path);

    // Создаём новый архив с объединённым содержимым
    ArchiveWriter writer;
    writer.WriteArchive(archive_name, existing_paths);

    std::cout << "File appended to archive: " << file_path << std::endl;
}

// ============================================================================
// DeleteFile — удалить файл из архива
// ============================================================================
void ArchiveManager::DeleteFile(const std::string& archive_name,
                               const std::string& file_name) {
    // Читаем список файлов в архиве
    std::vector<FileInfo> files = ListFiles(archive_name);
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
    for (const auto& file_info : files1) {
        combined_files.push_back(file_info.name);
    }

    // Читаем файлы из второго архива
    auto files2 = ListFiles(archive2);
    for (const auto& file_info : files2) {
        // Проверяем дублирование
        bool duplicate = false;
        for (const auto& existing : combined_files) {
            if (existing == file_info.name) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            combined_files.push_back(file_info.name);
        }
    }

    // Создаём объединённый архив
    ArchiveWriter writer;
    writer.WriteArchive(output, combined_files);

    std::cout << "Archives concatenated: " << archive1 << " + " << archive2 
              << " -> " << output << std::endl;
}
