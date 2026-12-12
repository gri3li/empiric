// A prototype: a graph as a read-only file system, a directory per node. The
// layout of the tree is in tree.h.
//
//   tfvfs <graph> <dir> [options of FUSE]
//
// mounts the GraphDef in <graph> (.pbtxt is text, any other name binary) at
// <dir>; fusermount3 -u <dir> unmounts. The GraphDef is the only source of
// truth: the operations of FUSE, in operations/, get it in the state as
// private_data and make the tree from it on demand.

#include <cstdio>
#include <exception>
#include <vector>

#include "fuse_api.h"
#include "graph/graph.h"
#include "operations/getattr.h"
#include "operations/read.h"
#include "operations/readdir.h"
#include "operations/readlink.h"
#include "state.h"

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <graph> <dir> [options of FUSE]\n", argv[0]);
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
    // FUSE gets the arguments without <graph>.
    std::vector<char*> args = {argv[0]};
    args.insert(args.end(), argv + 2, argv + argc);
    fuse_operations operations{};
    operations.getattr = tfvfs::GetAttr;
    operations.readlink = tfvfs::ReadLink;
    operations.read = tfvfs::Read;
    operations.readdir = tfvfs::ReadDir;
    return fuse_main(static_cast<int>(args.size()), args.data(), &operations, &state);
}
