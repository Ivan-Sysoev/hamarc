#pragma once
#include <string>
#include <vector>

class ArchiveWriter {
public:
    void EncodeFile(std::ifstream& file, BitWriter& writer,
                    Hamming15& coder);

    void WriteArchive(const std::string &archive_name,
                      const std::vector<std::string> &file_paths);
};
