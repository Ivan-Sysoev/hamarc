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

struct Args {
    char archive_name[128];
    char delete_file[128];
    char positional_arg[128];
    char concat_archive[128];
};

// void CallFunctions(nargparse::ArgumentParser& parser, Flags& flags, Args& args, int argc, const char** argv) {
//     if (std::strlen(args.archive_name) == 0) {
//         throw std::runtime_error("Provide archive name / path");
//     }

//     if (flags.create_archive) {
//         HandleCreateArchive(parser, args);
//     }

//     if (flags.get_list) {
//         HandleListArchive(args);
//     }

//     if (flags.extract) {
//         HandleExtractArchive(parser, args);
//     }

//     if (flags.append) {
//         HandleAppendArchive(parser, args);
//     }

//     if (flags.delete_flag) {
//         HandleDeleteArchive(parser, args);
//     }

//     if (flags.concatenate) {
//         HandleConcatenateArchive(parser, args, argc, argv);
//     }
// }

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Provide arguments" << std::endl;
        return 1;
    }

    ArgParser parser(argc, argv);

    // std::vector<ArgParser::Flag> flags;
    // std::vector<std::string> file_paths;
    // ArgParser::BoolFlags bool_flags;

    parser.ParseArgs();
    

    for (ArgParser::Flag a : parser.flags) {
        std::cout << "Flag <" << a.name << ">:\n";
        for (std::string b : a.free_args) {
            std::cout << b << '\n';
        }
    }

    std::cout << "File paths: \n";
    for (std::string file : parser.file_paths) {
        std::cout << file << '\n';
    }

    if (parser.bool_flags.create) {
        std::cout << "Create flag!" << '\n';
    } 
    
    if (parser.bool_flags.list) {
        std::cout << "List flag!" << '\n';
    }

    // try {
    //     CallFunctions(parser, flags, args);
    // } catch(const std::exception& err) {
    //     std::cerr << err.what() << '\n';
    //     return 1;
    // }

    return 0;
};
