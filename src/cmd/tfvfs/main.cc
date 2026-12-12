// A prototype: a graph as a read-only file system, a directory per node. The
// layout of the tree is in tree.h.
//
//   tfvfs <graph> <dir> [-o port=<port>] [options of FUSE]
//
// mounts the GraphDef in <graph> (.pbtxt is text, any other name binary) at
// <dir>, with a server of TensorFlow at localhost:<port>, 2222 by default;
// fusermount3 -u <dir> unmounts. The GraphDef is the only source of truth: the
// operations of FUSE, in operations/, get it in the state as private_data and
// make the tree from it on demand.

#include <cstddef>
#include <cstdio>
#include <exception>
#include <vector>

#include "fuse_api.h"
#include "graph/graph.h"
#include "operations/getattr.h"
#include "operations/init.h"
#include "operations/read.h"
#include "operations/readdir.h"
#include "operations/readlink.h"
#include "state.h"

namespace {

// The options of tfvfs among those of FUSE: -o port=<port>.
struct Options {
    int port = 2222;
};

const fuse_opt kOptions[] = {
    {"port=%d", offsetof(Options, port), 0},
    FUSE_OPT_END,
};

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::fprintf(
            stderr, "usage: %s <graph> <dir> [-o port=<port>] [options of FUSE]\n", argv[0]);
        return 2;
    }
    // Lives until fuse_main returns, at the unmount.
    tfvfs::State state;
    try {
        state.def = tfvfs::LoadGraph(argv[1]);
    } catch (const std::exception& error) {
        // The messages of TensorFlow name the file.
        std::fprintf(stderr, "%s: %s\n", argv[0], error.what());
        return 1;
    }
    tfvfs::Reindex(state);
    // FUSE gets the arguments without <graph> and without the options of
    // tfvfs.
    std::vector<char*> argv_fuse = {argv[0]};
    argv_fuse.insert(argv_fuse.end(), argv + 2, argv + argc);
    fuse_args args = FUSE_ARGS_INIT(static_cast<int>(argv_fuse.size()), argv_fuse.data());
    Options options;
    if (fuse_opt_parse(&args, &options, kOptions, nullptr) != 0) {
        return 2;
    }
    state.port = options.port;
    fuse_operations operations{};
    operations.init = tfvfs::Init;
    operations.getattr = tfvfs::GetAttr;
    operations.readlink = tfvfs::ReadLink;
    operations.read = tfvfs::Read;
    operations.readdir = tfvfs::ReadDir;
    const int code = fuse_main(args.argc, args.argv, &operations, &state);
    fuse_opt_free_args(&args);
    // fuse_main gives 0 after fuse_exit in Init.
    return state.server_error.empty() ? code : 1;
}
