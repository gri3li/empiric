// The settings of tfvfsd: from flags, variables of the environment and
// defaults. The options, with their help, are in settings.cc, with CLI11.

#ifndef TFVFS_CMD_TFVFSD_SETTINGS_H_
#define TFVFS_CMD_TFVFSD_SETTINGS_H_

#include <stdexcept>
#include <string>

namespace tfvfs {

struct Settings {
    std::string graph;      // the GraphDef: .pbtxt is text, binary otherwise
    std::string mountpoint; // a directory
    int port = 0;           // of the server of TensorFlow
    bool debug = false;     // FUSE logs every request
};

// A wrong command line, with a message for the user: tfvfsd exits 2.
struct SettingsError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Fills `settings` from the command line and the environment. Returns false
// after printing --help or --version: tfvfsd exits 0. Throws SettingsError.
bool ParseSettings(int argc, char** argv, Settings& settings);

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_SETTINGS_H_
