// empiric: the client of a mount of empiricd, for what files alone do not give.
// main() is the router: it builds the tree of commands, one call per node,
// parses the command line and turns errors into exit codes. A command is in
// commands/, one per file; see README.md.

#include <CLI/CLI.hpp>
#include <exception>
#include <memory>

#include "cli11/formatter.h"
#include "commands/empiric.h"
#include "commands/empiric_board.h"
#include "commands/empiric_board_down.h"
#include "commands/empiric_board_ls.h"
#include "commands/empiric_board_status.h"
#include "commands/empiric_board_up.h"
#include "commands/empiric_mount.h"
#include "commands/empiric_mount_down.h"
#include "commands/empiric_mount_ls.h"
#include "commands/empiric_mount_status.h"
#include "commands/empiric_mount_up.h"
#include "commands/empiric_node.h"
#include "commands/empiric_node_consumers.h"
#include "commands/empiric_node_feeds.h"
#include "commands/empiric_node_graph.h"
#include "commands/empiric_node_inputs.h"
#include "commands/empiric_node_mk.h"
#include "commands/empiric_node_rm.h"
#include "commands/empiric_node_run.h"
#include "commands/empiric_node_set.h"
#include "commands/empiric_reference.h"
#include "commands/empiric_reference_op.h"
#include "commands/empiric_reference_ops.h"
#include "log/log.h"

int main(int argc, char* argv[]) {
    CLI::App app("The client of a mount of empiricd.", "empiric");
    // Before the commands, which take it from their parent.
    app.formatter(std::make_shared<empiric::cli11::Formatter>());
    empiric::Empiric(app);
    CLI::App& node = empiric::EmpiricNode(app);
    empiric::EmpiricNodeInputs(node);
    empiric::EmpiricNodeConsumers(node);
    empiric::EmpiricNodeFeeds(node);
    empiric::EmpiricNodeGraph(node);
    // The commands used most, at the root too, as docker run is docker
    // container run: the same function adds each to both, no copy of it.
    // `empiric run` is `empiric node run`; a node file runs as the latter.
    using Add = CLI::App* (*)(CLI::App&);
    for (const Add add : {
             &empiric::EmpiricNodeMk,
             &empiric::EmpiricNodeSet,
             &empiric::EmpiricNodeRm,
             &empiric::EmpiricNodeRun,
         }) {
        add(node);
        add(app)->group(empiric::cli11::kCommon);
    }
    CLI::App& reference = empiric::EmpiricReference(app);
    empiric::EmpiricReferenceOps(reference);
    empiric::EmpiricReferenceOp(reference);
    CLI::App& mount = empiric::EmpiricMount(app);
    empiric::EmpiricMountUp(mount);
    empiric::EmpiricMountDown(mount);
    empiric::EmpiricMountStatus(mount);
    empiric::EmpiricMountLs(mount);
    CLI::App& board = empiric::EmpiricBoard(app);
    empiric::EmpiricBoardUp(board);
    empiric::EmpiricBoardDown(board);
    empiric::EmpiricBoardStatus(board);
    empiric::EmpiricBoardLs(board);
    // After their commands: CLI11 gives a new command the group of its
    // parent, and the commands of a group are under "Commands:".
    for (CLI::App* group : {&node, &reference, &mount, &board}) {
        group->group(empiric::cli11::kManagement);
    }

    try {
        app.parse(argc, argv);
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
