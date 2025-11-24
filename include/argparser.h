#ifndef ARGPARSER_H
#define ARGPARSER_H

#include <vector>
#include <string>

static const std::vector<std::string> kFlagsWithoutArgs = {"-l", "--list", "-c", "--create"};
static const std::vector<std::string> kFlagsWithOneArg = {"f", "file", "d", "delete", "a", "append", "x", "extract"};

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

    bool IsOneArgFlag(const std::string& flag_name);
    bool IsFlagWithoutArgs(const std::string& flag);
    void ParseArgs();
};

#endif