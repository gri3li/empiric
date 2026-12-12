// The command line of a command: options from flags, variables of the
// environment and defaults, described once in a table that also gives --help.

#ifndef TFVFS_CLI_CLI_H_
#define TFVFS_CLI_CLI_H_

#include <climits>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace tfvfs::cli {

// The default of a required option: its flag or its variable must be given.
inline constexpr const char* kRequired = nullptr;

// Where an option puts its value. A bool is a flag without a value.
using Target = std::variant<std::string*, int*, bool*>;

// An option: `--name <value>` or `--name=<value>`, the variable `env`, and the
// default. All three are text and go through the same parsing.
struct Option {
    const char* name;     // the flag without "--", such as "port"
    const char* env;      // the variable, such as "TFVFS_PORT"; nullptr: none
    const char* value;    // the value in --help, such as "<n>"; "" for a bool
    const char* fallback; // the default as text, such as "2222"; or kRequired
    const char* help;     // one line
    Target target;
    int min = INT_MIN; // the range of an int
    int max = INT_MAX;
};

// What --help and --version say about the command.
struct Program {
    const char* name;       // such as "tfvfsd"
    const char* about;      // a paragraph after the usage line
    const char* version;    // the line of --version
    const char* notes = ""; // text after the options, as is
};

// A wrong command line: an unknown option, a bad value, a missing option.
struct Error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Fills the targets of `options`: the default, then the variable, then the
// flag, each wins over the one before. An empty variable counts as not set.
// Returns false after printing --help or --version to stdout: the command
// should exit 0. Throws Error.
bool Parse(const Program& program, const std::vector<Option>& options,
           int argc, char** argv);

// The text of --help.
std::string Help(const Program& program, const std::vector<Option>& options);

} // namespace tfvfs::cli

#endif // TFVFS_CLI_CLI_H_
