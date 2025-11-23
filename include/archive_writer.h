#ifndef ARCHIVE_WRITER_H
#define ARCHIVE_WRITER_H

#include <string>
#include <vector>
#include <fstream>
#include "bit_writer.h"
#include "hamming15.hpp"

class ArchiveWriter {
public:
    void EncodeFile(std::ifstream& file, BitWriter& writer,
                    Hamming15& coder);

    void WriteFile(std::fstream& out, const std::string& file_path,
                   Hamming15& coder);

    void WriteArchive(const std::string &archive_name,
                      const std::vector<std::string> &file_paths);
};

#endif