#include <iostream>
#include <vector>
#include <string>

#include "archive_manager.h"
#include "archive_writer.h"
#include "bit_writer.h"
#include "archive_reader.h"
#include "bit_reader.h"
#include "hamming15.hpp"

const size_t kMaxPathLength = 1024;

// struct Flags {
//     bool get_list = false;
//     bool create_archive = false;
//     bool extract = false;
//     bool append = false;
//     bool delete_flag = false;
//     bool concatenate = false;
// };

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
struct Flag {
    std::string name;
    std::vector<std::string> free_args;
};

static const std::vector<std::string> flags_without_args = {"-l", "--list", "-c", "--create"};

struct BoolFlags {
    bool list = false;
    bool create = false;
};

static bool IsFlagWithoutArgs(std::string& flag, BoolFlags& bool_flags) {
    for (int i = 0; i < 4; i++) {
        if (flags_without_args[i] == flag) {
            if (i <= 1) {
                bool_flags.list = true;
            } else {
                bool_flags.create = true;
            }
            return true;
        }
    }
    return false;
}

static void ParseArgs(int argc, char** argv, std::vector<Flag>& flags, std::vector<std::string>& file_paths, BoolFlags& bool_flags) {
    Flag cur_flag;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg[0] == '-') {
            if (!cur_flag.name.empty()) {
                flags.push_back(cur_flag);
                cur_flag.free_args.clear();
                cur_flag.name.clear();
            }

            if (IsFlagWithoutArgs(arg, bool_flags)) continue;

            if (arg[1] != '-') {
                cur_flag.name = arg.substr(1);
            } else {
                size_t pos = arg.find('=');
                if (pos == std::string::npos) {
                    cur_flag.name = arg.substr(2);
                } else {
                    cur_flag.name = arg.substr(2, pos-2);
                    cur_flag.free_args.push_back(arg.substr(pos + 1));
                    
                    flags.push_back(cur_flag);
                    cur_flag.name.clear();
                    cur_flag.free_args.clear();
                }
            }
        } else {
            if (cur_flag.name.empty()) {
                file_paths.push_back(arg);
            } else {
                cur_flag.free_args.push_back(arg);
            }
        }
    }

    if (!cur_flag.name.empty()) {
        flags.push_back(cur_flag);
    }
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Provide arguments" << std::endl;
        return 1;
    }

    std::vector<Flag> flags;
    std::vector<std::string> file_paths;
    BoolFlags bool_flags;

    ParseArgs(argc, argv, flags, file_paths, bool_flags);

    for (Flag a : flags) {
        std::cout << "Flag <" << a.name << ">:\n";
        for (std::string b : a.free_args) {
            std::cout << b << '\n';
        }
    }

    std::cout << "File paths: \n";
    for (std::string file : file_paths) {
        std::cout << file << '\n';
    }

    if (bool_flags.create) {
        std::cout << "Create flag!" << '\n';
    } 
    
    if (bool_flags.list) {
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
