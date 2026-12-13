#include "settings.h"

#include <cstdlib>
#include <string>

#include <CLI/CLI.hpp>

namespace tfvfs {

bool ParseSettings(int argc, char** argv, Settings& settings) {
    CLI::App app(
        "Mounts a graph of TensorFlow as a read-only file system and runs a\n"
        "server of TensorFlow at grpc://localhost:<port>, in the foreground.\n"
        "SIGINT or SIGTERM unmounts and exits; so does fusermount3 -u.",
        "tfvfsd");
    app.set_version_flag("--version", "tfvfsd 0.1.0");
    app.footer(
        "variables of TensorFlow:\n"
        "  TF_CPP_MIN_LOG_LEVEL   0 shows all its logs, 1 hides INFO, 2 WARNING too,\n"
        "                         3 ERROR too");
    // A flag wins over its variable, a variable over the default; an empty
    // variable counts as not set.
    app.add_option("--graph", settings.graph,
                   "the GraphDef: .pbtxt is text, any other name binary")
        ->envname("TFVFS_GRAPH")
        ->type_name("<path>")
        ->required();
    app.add_option("--mountpoint", settings.mountpoint, "the directory to mount the graph at")
        ->envname("TFVFS_MOUNTPOINT")
        ->type_name("<dir>")
        ->required();
    app.add_option("--port", settings.port,
                   "the port of the server of TensorFlow, on all the interfaces")
        ->envname("TFVFS_PORT")
        ->type_name("<n>")
        ->default_val(2222)
        ->check(CLI::Range(1, 65535));
    app.add_flag("--debug", settings.debug, "log every request of FUSE")
        ->envname("TFVFS_DEBUG");
    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& error) {
        // --help and --version come as errors with the code 0.
        if (error.get_exit_code() == static_cast<int>(CLI::ExitCodes::Success)) {
            app.exit(error);
            return false;
        }
        throw SettingsError(error.what());
    }
    // CLI11 skips a variable whose value fails the check, such as
    // TFVFS_PORT=abc, and takes the default: tfvfsd refuses it instead.
    for (const CLI::Option* option : app.get_options()) {
        const std::string& env = option->get_envname();
        const char* value = env.empty() ? nullptr : std::getenv(env.c_str());
        if (value != nullptr && *value != '\0' && option->count() == 0) {
            throw SettingsError("$" + env + ": " + value + " is not a value of " +
                                option->get_name());
        }
    }
    return true;
}

} // namespace tfvfs
