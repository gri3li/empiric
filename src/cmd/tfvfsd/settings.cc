#include "settings.h"

#include <vector>

#include "cli/cli.h"

namespace tfvfs {

bool ParseSettings(int argc, char** argv, Settings& settings) {
    const cli::Program program{
        "tfvfsd",
        "Mounts a graph of TensorFlow as a read-only file system and runs a\n"
        "server of TensorFlow at grpc://localhost:<port>, in the foreground.\n"
        "SIGINT or SIGTERM unmounts and exits; so does fusermount3 -u.",
        "tfvfsd 0.1.0",
        "variables of TensorFlow:\n"
        "  TF_CPP_MIN_LOG_LEVEL   0 shows all its logs, 1 hides INFO, 2 WARNING too,\n"
        "                         3 ERROR too\n",
    };
    const std::vector<cli::Option> options = {
        {"graph", "TFVFS_GRAPH", "<path>", cli::kRequired,
         "the GraphDef: .pbtxt is text, any other name binary", &settings.graph},
        {"mountpoint", "TFVFS_MOUNTPOINT", "<dir>", cli::kRequired,
         "the directory to mount the graph at", &settings.mountpoint},
        {"port", "TFVFS_PORT", "<n>", "2222",
         "the port of the server of TensorFlow, on all the interfaces",
         &settings.port, 1, 65535},
        {"debug", "TFVFS_DEBUG", "", "false", "log every request of FUSE",
         &settings.debug},
    };
    return cli::Parse(program, options, argc, argv);
}

} // namespace tfvfs
