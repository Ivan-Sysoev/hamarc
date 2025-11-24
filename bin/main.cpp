#include <iostream>
#include <vector>
#include <string>

#include "archive_manager.h"
#include "archive_writer.h"
#include "bit_writer.h"
#include "archive_reader.h"
#include "bit_reader.h"
#include "hamming15.hpp"

#include "argparser.h"

const size_t kMaxPathLength = 1024;

struct Flags {
    bool get_list = false;
    bool create_archive = false;
};

struct Args {
    char archive_name[128];
    char delete_file[128];
    char positional_arg[128];
};

void CallFunctions(nargparse::ArgumentParser& parser, Flags& flags, Args& args) {
    ArchiveManager manager;
    ArchiveWriter writer;

    if (std::strlen(args.archive_name) == 0) {
        throw std::runtime_error("Provide archive name / path");
    }

    if (flags.create_archive) {
        if (std::strlen(args.positional_arg) != 0) {
            int files_count = nargparse::GetRepeatedCount(parser, "Files / Archives paths");
            std::vector<std::string> file_paths;
            const char* temp_arg = nullptr;
            
            for (int i = 0; i < files_count; i++) {
                nargparse::GetRepeated(parser, "Files / Archives paths", i, &temp_arg);
                if (temp_arg != nullptr) {
                    file_paths.push_back(temp_arg);
                }
            }
                
            for (std::string str : file_paths) std::cout << "filename: " << str << '\n';
            // writer.WriteArchive(args.archive_name, file_paths);
        } else {
            throw std::runtime_error("Provide file paths to create archive");
        }
    }

    if (flags.get_list) {
        std::vector<std::string> filenames = manager.ListFiles(args.archive_name);
        for (std::string file : filenames) std::cout << file << '\n';
    }

    if (std::strlen(args.delete_file) != 0) {
        int delete_files_count = nargparse::GetRepeatedCount(parser, "--delete");
        const char* temp_delete = nullptr;

        for (int i = 0; i < delete_files_count; i++) {
            nargparse::GetRepeated(parser, "--delete", i, &temp_delete);
            if (temp_delete != nullptr) {
                std::cout << "Delete file: " << temp_delete << '\n';
                manager.DeleteFile(args.archive_name, temp_delete);
            }
        }
    }
}

void SetUpParser(nargparse::ArgumentParser& parser, Flags& flags, Args& args) {
    nargparse::AddArgument(parser, "-f", "--file", &args.archive_name, "Archive file path", nargparse::kNargsRequired);
    nargparse::AddArgument(parser, "-d", "--delete", &args.delete_file, "Delete file from archive", nargparse::kNargsOneOrMore);

    nargparse::AddFlag(parser, "-l", "--list", &flags.get_list, "List of files in archive", false);
    nargparse::AddFlag(parser, "-c", "--create", &flags.create_archive, "Create new archive", false);

    nargparse::AddArgument(parser, &args.positional_arg, "Files / Archives paths", nargparse::kNargsOneOrMore);
}

int main(int argc, char** argv) {
    nargparse::ArgumentParser parser = nargparse::CreateParser("HamArc", kMaxPathLength);

    Flags flags;
    Args args;
    SetUpParser(parser, flags, args);
    
    nargparse::Parse(parser, argc, const_cast<const char**>(argv));

    try {
        CallFunctions(parser, flags, args);
    }
    catch(const std::exception& err) {
        std::cerr << err.what() << '\n';
        return 1;
    }

    return 0;
};
