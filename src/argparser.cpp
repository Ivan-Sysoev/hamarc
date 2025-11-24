#include "argparser.h"
#include <vector>
#include <string>

bool ArgParser::IsFlagWithoutArgs(const std::string& flag) {
    for (int i = 0; i < kFlagsWithoutArgs.size(); i++) {
        if (kFlagsWithoutArgs[i] == flag) {
            if (i <= 1) {
                bool_flags.list = true;
            } else if (i <= 3) {
                bool_flags.create = true;
            }
            return true;
        }
    }
    return false;
}

bool ArgParser::IsOneArgFlag(const std::string& flag_name) {
    for (std::string a : kFlagsWithOneArg) {
        if (a == flag_name) return true;
    }
    return false;
}

void ArgParser::ParseArgs() {
    Flag cur_flag;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg[0] == '-') {
            if (!cur_flag.name.empty()) {
                flags.push_back(cur_flag);
                cur_flag.free_args.clear();
                cur_flag.name.clear();
            }

            if (IsFlagWithoutArgs(arg)) continue;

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
                bool concat = (cur_flag.name == "A" || cur_flag.name == "concatenate") && cur_flag.free_args.size() == 2;
                if (concat || IsOneArgFlag(cur_flag.name)) {
                    flags.push_back(cur_flag);
                    cur_flag.name.clear();
                    cur_flag.free_args.clear();
                }
            }
        }
    }

    if (!cur_flag.name.empty()) {
        flags.push_back(cur_flag);
    }
}
