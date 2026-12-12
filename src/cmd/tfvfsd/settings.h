// The settings of tfvfsd: from flags, variables of the environment and
// defaults. The table of the options, with their help, is in settings.cc.

#ifndef TFVFS_CMD_TFVFSD_SETTINGS_H_
#define TFVFS_CMD_TFVFSD_SETTINGS_H_

#include <string>

namespace tfvfs {

struct Settings {
    std::string graph;      // the GraphDef: .pbtxt is text, binary otherwise
    std::string mountpoint; // a directory
    int port = 0;           // of the server of TensorFlow
    bool debug = false;     // FUSE logs every request
};

// Fills `settings` from the command line and the environment. Returns false
// after printing --help or --version: tfvfsd exits 0. Throws cli::Error.
bool ParseSettings(int argc, char** argv, Settings& settings);

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_SETTINGS_H_
