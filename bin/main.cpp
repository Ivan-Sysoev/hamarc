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
        // std::cout << "Flag <" << a.name << ">:\n";
        if (flag.name == "-a" || flag.name == "--append") {
            if (flag.free_args.empty()) {
                throw std::runtime_error("Provide file path for append");
            }
            
            manager.AppendFile(archive_name, flag.free_args[0]);
        }
    }

    // std::cout << "File paths: \n";
    // for (std::string file : parser.file_paths) {
    //     std::cout << file << '\n';
    // }

    // if (parser.bool_flags.create) {
    //     std::cout << "Create flag!" << '\n';
    // } 
    
    // if (parser.bool_flags.list) {
    //     std::cout << "List flag!" << '\n';
    // }

    // try {
    //     CallFunctions(parser, flags, args);
    // } catch(const std::exception& err) {
    //     std::cerr << err.what() << '\n';
    //     return 1;
    // }

    return 0;
};
