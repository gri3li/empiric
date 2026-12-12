#include "cli/cli.h"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <set>
#include <string_view>

namespace tfvfs::cli {
namespace {

std::string Flag(const Option& option) {
    return std::string("--") + option.name;
}

bool IsBool(const Option& option) {
    return std::holds_alternative<bool*>(option.target);
}

// Puts `text` into the target of `option`. `from` names where the text came
// from in an error: "--port", "$TFVFS_PORT".
void Set(const Option& option, const std::string& text,
         const std::string& from) {
    if (auto* target = std::get_if<std::string*>(&option.target)) {
        **target = text;
    } else if (auto* target = std::get_if<int*>(&option.target)) {
        int number = 0;
        const char* end = text.data() + text.size();
        const auto [rest, error] = std::from_chars(text.data(), end, number);
        if (text.empty() || error != std::errc() || rest != end) {
            throw Error(from + ": " + text + " is not a number");
        }
        if (number < option.min || number > option.max) {
            throw Error(from + ": " + text + " is not in " +
                        std::to_string(option.min) + ".." +
                        std::to_string(option.max));
        }
        **target = number;
    } else {
        bool* flag = std::get<bool*>(option.target);
        if (text == "1" || text == "true" || text == "yes") {
            *flag = true;
        } else if (text == "0" || text == "false" || text == "no") {
            *flag = false;
        } else {
            throw Error(from + ": " + text +
                        " is not one of 1, true, yes, 0, false, no");
        }
    }
}

const Option* Find(const std::vector<Option>& options, std::string_view name) {
    for (const Option& option : options) {
        if (name == option.name) {
            return &option;
        }
    }
    return nullptr;
}

} // namespace

bool Parse(const Program& program, const std::vector<Option>& options,
           int argc, char** argv) {
    // --help and --version first: they work with any other arguments.
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            std::cout << Help(program, options);
            return false;
        }
    }
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--version") {
            std::cout << program.version << '\n';
            return false;
        }
    }

    std::set<const Option*> given;
    for (const Option& option : options) {
        if (option.fallback != kRequired) {
            Set(option, option.fallback, "the default of " + Flag(option));
            given.insert(&option);
        }
        const char* value = option.env ? std::getenv(option.env) : nullptr;
        if (value && *value) {
            Set(option, value, std::string("$") + option.env);
            given.insert(&option);
        }
    }

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg.rfind("--", 0) != 0 || arg == "--") {
            throw Error(arg[0] == '-' ? "unknown option " + arg + ", see --help"
                                      : "unexpected argument " + arg +
                                            ", see --help");
        }
        const size_t equals = arg.find('=');
        const std::string name = arg.substr(2, equals - 2);
        const Option* option = Find(options, name);
        if (!option) {
            throw Error("unknown option --" + name + ", see --help");
        }
        if (IsBool(*option)) {
            if (equals != std::string::npos) {
                throw Error(Flag(*option) + " takes no value");
            }
            Set(*option, "true", Flag(*option));
        } else if (equals != std::string::npos) {
            Set(*option, arg.substr(equals + 1), Flag(*option));
        } else if (i + 1 < argc) {
            Set(*option, argv[++i], Flag(*option));
        } else {
            throw Error(Flag(*option) + " needs a value " + option->value);
        }
        given.insert(option);
    }

    for (const Option& option : options) {
        if (!given.count(&option)) {
            throw Error(option.env ? Flag(option) + " or $" + option.env +
                                         " is required"
                                   : Flag(option) + " is required");
        }
    }
    return true;
}

std::string Help(const Program& program, const std::vector<Option>& options) {
    std::vector<std::string> flags;
    size_t width = std::strlen("-h, --help");
    for (const Option& option : options) {
        std::string flag = Flag(option);
        if (*option.value) {
            flag += std::string(" ") + option.value;
        }
        width = std::max(width, flag.size());
        flags.push_back(flag);
    }
    width += 3;
    const std::string indent(2 + width, ' ');
    auto line = [&](const std::string& flag, const std::string& help) {
        return "  " + flag + std::string(width - flag.size(), ' ') + help +
               '\n';
    };

    std::string text = std::string("usage: ") + program.name + " [options]\n\n" +
                       program.about + "\n\noptions:\n";
    bool any_env = false;
    for (size_t i = 0; i < options.size(); ++i) {
        const Option& option = options[i];
        text += line(flags[i], option.help);
        std::string source;
        if (option.env) {
            source = std::string("$") + option.env + ", ";
            any_env = true;
        }
        source += option.fallback == kRequired
                      ? std::string("required")
                      : std::string("default ") + option.fallback;
        text += indent + source + '\n';
    }
    text += line("-h, --help", "show this help");
    text += line("--version", "show the version");
    if (any_env) {
        text += "\nA flag wins over its variable, a variable over the "
                "default.\nAn empty variable counts as not set.\n";
    }
    if (*program.notes) {
        text += std::string("\n") + program.notes;
    }
    return text;
}

} // namespace tfvfs::cli
