// The router of empiric: it builds the tree of commands, one call per node,
// parses the command line, runs the command and turns errors into exit codes. A
// command is in its group's directory of handlers/, one per file; see README.md.

#pragma once

namespace empiric::cmd::empiric {

    class Router {
      public:
        // Runs the command line and gives its exit code: 0, 1 for an error of a
        // command, 2 for an invalid command line.
        int Run(int argc, const char* const* argv) const;
    };

}
