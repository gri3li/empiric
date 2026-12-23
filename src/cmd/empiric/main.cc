// empiric: the client of a mount of empiricd, for what files alone do not give.
// main() is the router: it builds the tree of commands, one call per node,
// parses the command line and turns errors into exit codes. A command is in
// its group's directory of handlers/, one per file; see README.md.

#include "cmd/empiric/handlers/main/main.h"

#include <CLI/CLI.hpp>
#include <exception>
#include <memory>

#include "cli11/formatter.h"
#include "cmd/empiric/handlers/board/down.h"
#include "cmd/empiric/handlers/board/inspect.h"
#include "cmd/empiric/handlers/board/ls.h"
#include "cmd/empiric/handlers/board/main.h"
#include "cmd/empiric/handlers/board/show.h"
#include "cmd/empiric/handlers/board/up.h"
#include "cmd/empiric/handlers/fn/ch.h"
#include "cmd/empiric/handlers/fn/ls.h"
#include "cmd/empiric/handlers/fn/main.h"
#include "cmd/empiric/handlers/fn/mk.h"
#include "cmd/empiric/handlers/fn/mv.h"
#include "cmd/empiric/handlers/fn/rm.h"
#include "cmd/empiric/handlers/fn/show.h"
#include "cmd/empiric/handlers/mount/down.h"
#include "cmd/empiric/handlers/mount/ls.h"
#include "cmd/empiric/handlers/mount/main.h"
#include "cmd/empiric/handlers/mount/show.h"
#include "cmd/empiric/handlers/mount/up.h"
#include "cmd/empiric/handlers/node/ch.h"
#include "cmd/empiric/handlers/node/main.h"
#include "cmd/empiric/handlers/node/mk.h"
#include "cmd/empiric/handlers/node/rm.h"
#include "cmd/empiric/handlers/node/run.h"
#include "cmd/empiric/handlers/node/show.h"
#include "cmd/empiric/handlers/op/ls.h"
#include "cmd/empiric/handlers/op/main.h"
#include "cmd/empiric/handlers/op/show.h"
#include "cmd/empiric/handlers/tensor/diff.h"
#include "cmd/empiric/handlers/tensor/main.h"
#include "log/log.h"

// The commands, by their path: cli::op::Ls() is handlers/op/ls.h.
namespace cli = empiric::cmd::empiric::handlers;

int main(int argc, char* argv[]) {
    CLI::App app("The client of a mount of empiricd", "empiric");
    // Before the commands, which take it from their parent.
    app.formatter(std::make_shared<empiric::cli11::Formatter>());
    cli::main::Main(app);
    CLI::App& node = cli::node::Main(app);
    // run is of node only: a node file runs itself, by its shebang
    // `empiric node run`, so the root needs none.
    cli::node::Run(node);
    // The commands used most, at the root too, as docker run is docker
    // container run: the same function adds each to both, no copy of it.
    // `empiric show` is `empiric node show`. By use, as docker's: look
    // first, rm, which loses, last.
    using Add = CLI::App* (*)(CLI::App&);
    for (const Add add : {
             &cli::node::Show,
             &cli::node::Mk,
             &cli::node::Ch,
             &cli::node::Rm,
         }) {
        add(node);
        add(app)->group(empiric::cli11::kCommon);
    }
    // The functions, after the nodes: a body is of nodes too.
    CLI::App& fn = cli::fn::Main(app);
    cli::fn::Ls(fn);
    cli::fn::Show(fn);
    cli::fn::Mk(fn);
    cli::fn::Ch(fn);
    cli::fn::Mv(fn);
    cli::fn::Rm(fn);
    CLI::App& mount = cli::mount::Main(app);
    cli::mount::Up(mount);
    cli::mount::Down(mount);
    cli::mount::Show(mount);
    cli::mount::Ls(mount);
    CLI::App& board = cli::board::Main(app);
    cli::board::Up(board);
    cli::board::Down(board);
    cli::board::Show(board);
    cli::board::Ls(board);
    cli::board::Inspect(board);
    // The groups of no mount, last: the ops of TensorFlow, then files of tensors.
    CLI::App& op = cli::op::Main(app);
    cli::op::Ls(op);
    cli::op::Show(op);
    CLI::App& tensor = cli::tensor::Main(app);
    cli::tensor::Diff(tensor);
    // After their commands: CLI11 gives a new command the group of its
    // parent, and the commands of a group are under "Commands:".
    for (CLI::App* group : {&node, &fn, &mount, &board, &op, &tensor}) {
        group->group(empiric::cli11::kManagement);
    }

    try {
        app.parse(argc, argv);
    } catch (const CLI::RuntimeError& error) {
        // A command that has told all, such as tensor diff of tensors that
        // differ: its code, and no message. Before ParseError, its base.
        return error.get_exit_code();
    } catch (const CLI::ParseError& error) {
        // --help and --version come as errors with the code 0.
        if (error.get_exit_code() == static_cast<int>(CLI::ExitCodes::Success)) {
            return app.exit(error);
        }
        empiric::log::Error(error.what());
        return 2;
    } catch (const std::exception& error) {
        // An error of a command, such as a file that is not a node.
        empiric::log::Error(error.what());
        return 1;
    }
    return 0;
}
