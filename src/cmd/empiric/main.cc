// empiric: the client of a mount of empiricd, for what files alone do not give.
// main() is the router: it builds the tree of commands, one call per node,
// parses the command line and turns errors into exit codes. A command is in
// its group's directory, one per file; see README.md.

#include "cmd/empiric/main/main.h"

#include <CLI/CLI.hpp>
#include <exception>
#include <memory>

#include "cli11/formatter.h"
#include "cmd/empiric/board/down.h"
#include "cmd/empiric/board/inspect.h"
#include "cmd/empiric/board/ls.h"
#include "cmd/empiric/board/main.h"
#include "cmd/empiric/board/show.h"
#include "cmd/empiric/board/up.h"
#include "cmd/empiric/fn/ch.h"
#include "cmd/empiric/fn/ls.h"
#include "cmd/empiric/fn/main.h"
#include "cmd/empiric/fn/mk.h"
#include "cmd/empiric/fn/mv.h"
#include "cmd/empiric/fn/rm.h"
#include "cmd/empiric/fn/show.h"
#include "cmd/empiric/mount/down.h"
#include "cmd/empiric/mount/ls.h"
#include "cmd/empiric/mount/main.h"
#include "cmd/empiric/mount/show.h"
#include "cmd/empiric/mount/up.h"
#include "cmd/empiric/node/ch.h"
#include "cmd/empiric/node/main.h"
#include "cmd/empiric/node/mk.h"
#include "cmd/empiric/node/rm.h"
#include "cmd/empiric/node/run.h"
#include "cmd/empiric/node/show.h"
#include "cmd/empiric/op/ls.h"
#include "cmd/empiric/op/main.h"
#include "cmd/empiric/op/show.h"
#include "cmd/empiric/tensor/diff.h"
#include "cmd/empiric/tensor/main.h"
#include "log/log.h"

// The commands, by their path: cli::op::Ls() is op/ls.h.
namespace cli = empiric::cmd::empiric;

int main(int argc, char* argv[]) {
    CLI::App app("The client of a mount of empiricd", "empiric");
    // Before the commands, which take it from their parent.
    app.formatter(std::make_shared<empiric::cli11::Formatter>());
    empiric::Empiric(app);
    CLI::App& node = empiric::EmpiricNode(app);
    // run is of node only: a node file runs itself, by its shebang
    // `empiric node run`, so the root needs none.
    empiric::EmpiricNodeRun(node);
    // The commands used most, at the root too, as docker run is docker
    // container run: the same function adds each to both, no copy of it.
    // `empiric show` is `empiric node show`. By use, as docker's: look
    // first, rm, which loses, last.
    using Add = CLI::App* (*)(CLI::App&);
    for (const Add add : {
             &empiric::EmpiricNodeShow,
             &empiric::EmpiricNodeMk,
             &empiric::EmpiricNodeCh,
             &empiric::EmpiricNodeRm,
         }) {
        add(node);
        add(app)->group(empiric::cli11::kCommon);
    }
    // The functions, after the nodes: a body is of nodes too.
    CLI::App& fn = empiric::EmpiricFn(app);
    empiric::EmpiricFnLs(fn);
    empiric::EmpiricFnShow(fn);
    empiric::EmpiricFnMk(fn);
    empiric::EmpiricFnCh(fn);
    empiric::EmpiricFnMv(fn);
    empiric::EmpiricFnRm(fn);
    CLI::App& mount = empiric::EmpiricMount(app);
    empiric::EmpiricMountUp(mount);
    empiric::EmpiricMountDown(mount);
    empiric::EmpiricMountShow(mount);
    empiric::EmpiricMountLs(mount);
    CLI::App& board = empiric::EmpiricBoard(app);
    empiric::EmpiricBoardUp(board);
    empiric::EmpiricBoardDown(board);
    empiric::EmpiricBoardShow(board);
    empiric::EmpiricBoardLs(board);
    empiric::EmpiricBoardInspect(board);
    // The groups of no mount, last: the ops of TensorFlow, then files of tensors.
    CLI::App& op = cli::op::Main(app);
    cli::op::Ls(op);
    cli::op::Show(op);
    CLI::App& tensor = empiric::EmpiricTensor(app);
    empiric::EmpiricTensorDiff(tensor);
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
