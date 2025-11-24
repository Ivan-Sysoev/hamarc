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
    bool extract = false;
    bool append = false;
    bool delete_flag = false;
    bool concatenate = false;
};

struct Args {
    char archive_name[128];
    char delete_file[128];
    char positional_arg[128];
    char concat_archive[128];
};

void HandleCreateArchive(nargparse::ArgumentParser& parser, const Args& args) {
    if (std::strlen(args.positional_arg) == 0) {
        throw std::runtime_error("Provide file paths to create archive");
    }

    ArchiveWriter writer;
    int files_count = nargparse::GetRepeatedCount(parser, "Files / Archives paths");
    std::vector<std::string> file_paths;
    const char* temp_arg = nullptr;
    
    for (int i = 0; i < files_count; i++) {
        nargparse::GetRepeated(parser, "Files / Archives paths", i, &temp_arg);
        if (temp_arg != nullptr) {
            file_paths.push_back(temp_arg);
        }
    }
    
    writer.WriteArchive(args.archive_name, file_paths);
}

void HandleListArchive(const Args& args) {
    ArchiveManager manager;
    std::vector<std::string> filenames = manager.ListFiles(args.archive_name);
    for (const std::string& file : filenames) {
        std::cout << file << '\n';
    }
}

void HandleExtractArchive(nargparse::ArgumentParser& parser, const Args& args) {
    // Extract functionality would be implemented when ArchiveReader methods are available
    throw std::runtime_error("Extract functionality not yet implemented");
}

void HandleAppendArchive(nargparse::ArgumentParser& parser, const Args& args) {
    int append_count = nargparse::GetRepeatedCount(parser, "-a");
    const char* temp_file = nullptr;

    for (int i = 0; i < append_count; i++) {
        nargparse::GetRepeated(parser, "-a", i, &temp_file);
        if (temp_file != nullptr) {
            ArchiveManager::AppendFile(args.archive_name, temp_file);
        }
    }

    if (append_count == 0) {
        throw std::runtime_error("Provide file paths to append to archive");
    }
}

void HandleDeleteArchive(nargparse::ArgumentParser& parser, const Args& args) {
    ArchiveManager manager;
    int delete_count = nargparse::GetRepeatedCount(parser, "-d");
    const char* temp_delete = nullptr;

    for (int i = 0; i < delete_count; i++) {
        nargparse::GetRepeated(parser, "-d", i, &temp_delete);
        if (temp_delete != nullptr) {
            manager.DeleteFile(args.archive_name, temp_delete);
        }
    }
}

void HandleConcatenateArchive(nargparse::ArgumentParser& parser, const Args& args) {
    if (std::strlen(args.positional_arg) == 0) {
        throw std::runtime_error("Provide second archive path to concatenate");
    }

    std::string output_archive = args.archive_name;
    output_archive += ".concat";
    ArchiveManager::ConcatenateArchives(args.archive_name, args.positional_arg, output_archive);
}

void CallFunctions(nargparse::ArgumentParser& parser, Flags& flags, Args& args) {
    if (std::strlen(args.archive_name) == 0) {
        throw std::runtime_error("Provide archive name / path");
    }

    if (flags.create_archive) {
        HandleCreateArchive(parser, args);
    }

    if (flags.get_list) {
        HandleListArchive(args);
    }

    if (flags.extract) {
        HandleExtractArchive(parser, args);
    }

    if (flags.append) {
        HandleAppendArchive(parser, args);
    }

    if (flags.delete_flag) {
        HandleDeleteArchive(parser, args);
    }

    if (flags.concatenate) {
        HandleConcatenateArchive(parser, args);
    }
}

void SetUpParser(nargparse::ArgumentParser& parser, Flags& flags, Args& args) {
    nargparse::AddArgument(parser, "-f", "--file", &args.archive_name, "Archive file path", nargparse::kNargsRequired);
    
    nargparse::AddFlag(parser, "-c", "--create", &flags.create_archive, "Create new archive", false);
    nargparse::AddFlag(parser, "-l", "--list", &flags.get_list, "List of files in archive", false);
    nargparse::AddFlag(parser, "-x", "--extract", &flags.extract, "Extract files from archive", false);
    nargparse::AddFlag(parser, "-a", "--append", &flags.append, "Append file to archive", false);
    nargparse::AddFlag(parser, "-d", "--delete", &flags.delete_flag, "Delete file from archive", false);
    nargparse::AddFlag(parser, "-A", "--concatenate", &flags.concatenate, "Concatenate archives", false);

    nargparse::AddArgument(parser, &args.delete_file, "Delete file from archive", nargparse::kNargsOneOrMore);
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
