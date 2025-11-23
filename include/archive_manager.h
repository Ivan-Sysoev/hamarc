#pragma once
#include <string>
#include <vector>
#include <cstdint>

class ArchiveManager {
private:
    std::string filename;
public:
    static std::vector<std::string> ListFiles(const std::string& archive_name);
    
    static void AppendFile(const std::string& archive_name,
                          const std::string& file_path);

    static void DeleteFile(const std::string& archive_name,
                          const std::string& file_name);

    static void ConcatenateArchives(const std::string& archive1,
                                   const std::string& archive2,
                                   const std::string& output);
};
