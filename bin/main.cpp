#include <iostream>
#include <vector>
#include <string>

#include "include/archive_manager.h"
#include "include/archive_writer.h"
#include "include/bit_writer.h"
#include "include/archive_reader.h"
#include "include/bit_reader.h"
#include "include/hamming15.hpp"

#include <lib/argparser.h>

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

int main(int argc, char** argv) {
    nargparse::ArgumentParser parser = nargparse::CreateParser("HamArc", kMaxPathLength);

    Flags flags;
    Args args;
    SetUpParser(parser, flags, args);
};
// named args
// -d, --delete
// -x, --extract

// -a, --append


// flags
// -c, --create
// -l, --list

// -x, --extract

// -A, --concatenate

void CallFunctions(nargparse::ArgumentParser& parser, Flags& flags, Args& args) {
    ArchiveManager manager;
    ArchiveWriter writer;

    if (std::strlen(args.archive_name) == 0) {
        throw std::runtime_error("Provide archive name / path");
    }

    if (flags.create_archive) {
        if (std::strlen(args.positional_arg) != 0) {
            int files_count = nargparse::GetRepeatedCount(parser, "Files / Archives paths");
            std::vector<std::string> file_paths(files_count);

            for (int i = 0; i < files_count; i++) {
                nargparse::GetRepeated(parser, "Files / Archives paths", i, args.positional_arg);
                file_paths.push_back(args.positional_arg);
            }

            writer.WriteArchive(args.archive_name, file_paths);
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

        for (int i = 0; i < delete_files_count; i++) {
            nargparse::GetRepeated(parser, "--delete", i, args.delete_file);
            manager.DeleteFile(args.archive_name, args.delete_file);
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


static std::string ParseArchive(nargparse::ArgumentParser& parser) {
    char archive_name[128];
    nargparse::AddArgument(parser, "-f", "--file", &archive_name, "Archive filename", nargparse::kNargsRequired);
    return std::string(archive_name);
}