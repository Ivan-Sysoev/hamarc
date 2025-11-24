#ifndef ARGPARSER_H
#define ARGPARSER_H

#include <vector>
#include <string>

static const std::vector<std::string> flags_without_args = {"-l", "--list", "-c", "--create"};

class ArgParser {
private:
    int argc;
    char** argv;

public:
    struct BoolFlags {
        bool list = false;
        bool create = false;
    };

    struct Flag {
        std::string name;
        std::vector<std::string> free_args;
    };

    std::vector<Flag> flags;
    BoolFlags bool_flags;
    std::vector<std::string> file_paths;
    
    ArgParser(int argc_, char** argv_) 
        : argc(argc_)
        , argv(argv_) {}

    bool IsFlagWithoutArgs(std::string& flag);
    void ParseArgs();
};

#endif