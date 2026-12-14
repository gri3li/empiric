// tfvfs: the client of a mount of tfvfsd, for what files alone do not give.
// main() is the router: it builds the tree of commands, one call per node,
// parses the command line and turns errors into exit codes. A command is in
// commands/, one per file; see README.md.

#include <CLI/CLI.hpp>
#include <cstdio>
#include <exception>

#include "commands/tfvfs.h"
#include "commands/tfvfs_inputs.h"
#include "commands/tfvfs_run.h"

int main(int argc, char* argv[]) {
    CLI::App app("The client of a mount of tfvfsd.", "tfvfs");
    tfvfs::Tfvfs(app);
    tfvfs::TfvfsInputs(app);
    tfvfs::TfvfsRun(app);

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& error) {
        // --help and --version come as errors with the code 0.
        if (error.get_exit_code() == static_cast<int>(CLI::ExitCodes::Success)) {
            return app.exit(error);
        }
        std::fprintf(stderr, "tfvfs: %s\n", error.what());
        return 2;
    } catch (const std::exception& error) {
        // An error of a command, such as a file that is not a node.
        std::fprintf(stderr, "tfvfs: %s\n", error.what());
        return 1;
    }
    return 0;
}
