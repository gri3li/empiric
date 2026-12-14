// empiric: the client of a mount of empiricd, for what files alone do not give.
// main() is the router: it builds the tree of commands, one call per node,
// parses the command line and turns errors into exit codes. A command is in
// commands/, one per file; see README.md.

#include <CLI/CLI.hpp>
#include <cstdio>
#include <exception>
#include <memory>

#include "cli11/formatter.h"
#include "commands/empiric.h"
#include "commands/empiric_inputs.h"
#include "commands/empiric_run.h"

int main(int argc, char* argv[]) {
    CLI::App app("The client of a mount of empiricd.", "empiric");
    // Before the commands, which take it from their parent.
    app.formatter(std::make_shared<empiric::cli11::Formatter>());
    empiric::Empiric(app);
    empiric::EmpiricInputs(app);
    empiric::EmpiricRun(app);

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& error) {
        // --help and --version come as errors with the code 0.
        if (error.get_exit_code() == static_cast<int>(CLI::ExitCodes::Success)) {
            return app.exit(error);
        }
        std::fprintf(stderr, "empiric: %s\n", error.what());
        return 2;
    } catch (const std::exception& error) {
        // An error of a command, such as a file that is not a node.
        std::fprintf(stderr, "empiric: %s\n", error.what());
        return 1;
    }
    return 0;
}
