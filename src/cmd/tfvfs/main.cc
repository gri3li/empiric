// A prototype: a graph as a read-only file system, a directory per node.
//
//   nodes/y/def          the whole node, as in the GraphDef
//   nodes/y/op           Mul
//   nodes/y/attrs/T      type: DT_FLOAT
//   nodes/y/inputs/0     -> ../../x
//   nodes/y/calls/f      -> ../../../functions/f, when y calls a function
//
//   functions/f/def          the whole function, as in the GraphDef
//   functions/f/signature    its inputs, outputs and attributes
//   functions/f/attrs/<a>    an attribute of the function
//   functions/f/args/x       an input argument
//   functions/f/results/r    -> ../nodes/mul, the source of an output
//   functions/f/nodes/...    the nodes of its body, as in nodes/
//
//   tfvfs <graph> <dir> [options of FUSE]
//
// mounts the GraphDef in <graph> (.pbtxt is text, any other name binary) at
// <dir>; fusermount3 -u <dir> unmounts. The tree is in tree.cc, the operations
// of FUSE in operations/.

#include <cstdio>
#include <exception>
#include <vector>

#include "fuse_api.h"
#include "graph/graph.h"
#include "operations/getattr.h"
#include "operations/read.h"
#include "operations/readdir.h"
#include "operations/readlink.h"
#include "tree.h"

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <graph> <dir> [options of FUSE]\n", argv[0]);
        return 2;
    }
    try {
        tfvfs::MakeTree(tfvfs::LoadGraph(argv[1]));
    } catch (const std::exception& error) {
        // The messages of TensorFlow name the file.
        std::fprintf(stderr, "%s: %s\n", argv[0], error.what());
        return 1;
    }
    // FUSE gets the arguments without <graph>.
    std::vector<char*> args = {argv[0]};
    args.insert(args.end(), argv + 2, argv + argc);
    fuse_operations operations{};
    operations.getattr = tfvfs::GetAttr;
    operations.readlink = tfvfs::ReadLink;
    operations.read = tfvfs::Read;
    operations.readdir = tfvfs::ReadDir;
    return fuse_main(static_cast<int>(args.size()), args.data(), &operations, nullptr);
}
