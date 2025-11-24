#include <iostream>
#include <lib/argparser.h>
#include <vector>
#include <string>

const size_t kMaxPathLength = 1024;

struct Flags {
    bool get_list = false;
    bool create_archive = false;
};

int main(int argc, char** argv) {
    nargparse::ArgumentParser parser = nargparse::CreateParser("HamArc", kMaxPathLength);
    
    Flags flags;
    ParseFlags(parser, flags);
    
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


static void ParseFlags(nargparse::ArgumentParser& parser, Flags& flags) {

    nargparse::AddFlag(parser, "-l", "--list", &flags.get_list, "List of files in archive", false);
    nargparse::AddFlag(parser, "-c", "--create", &flags.create_archive, "Create new archive", false);
}

static std::string ParseArchive(nargparse::ArgumentParser& parser) {
    char archive_name[128];
    nargparse::AddArgument(parser, "-f", "--file", &archive_name, "Archive filename", nargparse::kNargsRequired);
    return std::string(archive_name);
}

static std::vector<std::string> ParseDelete(nargparse::ArgumentParser& parser) {
    char delete_file[128];
    nargparse::AddArgument(parser, "-d", "--delete", &delete_file, "Delete file from archive", nargparse::kNargsOneOrMore);
    int delete_files_count = nargparse::GetRepeatedCount(parser, "--delete");

    std::vector<std::string> delete_files(delete_files_count);
    if (delete_files_count == 1) {
        delete_files.push_back(std::string(delete_file));
    } else {
        for (int i = 0; i < delete_files_count; i++) {
            nargparse::GetRepeated(parser, "--delete", i, delete_file);
            delete_files.push_back(std::string(delete_file));
        }
    }
    return delete_files;
}