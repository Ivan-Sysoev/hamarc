#include <iostream>
#include <vector>
#include <string>

#include "argparser.h"
#include "archive_manager.h"
#include "archive_writer.h"
#include "bit_writer.h"
#include "archive_reader.h"
#include "bit_reader.h"
#include "hamming15.hpp"

const size_t kMaxPathLength = 1024;

static void ProcessFlag(const ArgParser::Flag& flag, const ArchiveManager& manager, const ArchiveWriter& writer, std::string archive_name) {
    if (flag.name == "a" || flag.name == "append") {
        if (flag.free_args.empty()) {
            throw std::runtime_error("Provide file path for append");
        }
        
        manager.AppendFile(archive_name, flag.free_args[0]);
    }
    
    if (flag.name == "x" || flag.name == "extract") {
        if (archive_name.empty()) {
            throw std::runtime_error("Provide archive path");
        }

        ArchiveReader reader;
        reader.Extract(archive_name);
        std::cout << "Extracted files from: " << archive_name << std::endl;
    }
    
    if (flag.name == "d" || flag.name == "delete") {
        if (archive_name.empty()) {
            throw std::runtime_error("Provide archive path");
        }
        
        if (flag.free_args.empty()) {
            throw std::runtime_error("Provide files to delete");
        }
        
        manager.DeleteFile(archive_name, flag.free_args);
        std::cout << "Deleted files from: " << archive_name << std::endl;
    }
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Provide arguments" << std::endl;
        return 1;
    }

    ArgParser parser(argc, argv);
    parser.ParseArgs();

    ArchiveManager manager;
    ArchiveWriter writer;

    std::string archive_name;
    for (ArgParser::Flag a : parser.flags) {
        if (a.name == "file" || a.name == "f") {
            archive_name = a.free_args[0];
            break;   
        }
    }

    if (parser.bool_flags.create) {
        if (parser.file_paths.empty()) {
            throw std::runtime_error("Provide files to create archive");
        }

        if (archive_name.empty()) {
            throw std::runtime_error("Provide archive path");
        }
        
        writer.WriteArchive(archive_name, parser.file_paths);
        std::cout << "Created archive: " << archive_name << "\nWith files: \n";
        for (std::string b : parser.file_paths) std::cout << b << '\n';
    }

    if (parser.bool_flags.list) {
        if (archive_name.empty()) {
            throw std::runtime_error("Provide archive path");
        }

        std::vector<std::string> filenames = manager.ListFiles(archive_name);
        
        std::cout << "List of files in archive \"" << archive_name << "\":\n";
        for (std::string filename : filenames) std::cout << filename << '\n';
    }

    for (ArgParser::Flag flag : parser.flags) {
        ProcessFlag(flag, manager, writer, archive_name);
    }

    return 0;
};
