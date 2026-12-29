// The layout of the tree of a mount: what a path means, and the path of a node.
// Shared by empiricd and empiric. Only the text of paths: whether a node, a
// scope or a function exists is for the one that has the graph.
//
//   .empiric/graph.pb            the whole GraphDef in the binary format, for the
//                                programs that read it: a copy, not to be changed
//   .empiric/server              the address of the server, grpc://localhost:<port>
//   .empiric/logdir              the directory of the events of TensorBoard
//   .empiric/ops/tensorflow/<Op> an op of TensorFlow, as empiric op show tells it
//   .empiric/ops/<lib>/<Op>      an op of a library of custom ops, <lib>.so
//   .empiric/ops/<lib>/.library  the path of the library
//   nodes/<scope>/<name>.pbtxt   the node <scope>/<name>; a directory is a scope
//   nodes/<scope>/.keep.pbtxt    the NoOp that mkdir makes, so the scope exists
//   library/<f>/function.pbtxt   the function f, without its body
//   library/<f>/nodes/...        the nodes of its body, as in nodes/
//   nodes/<scope>/<other>        a draft of empiricd, such as y.pbtxt~
//   library/<f>/<other>          a draft too, such as function.pbtxt~
//   resources/<scope>/<name>     the value of the resource <scope>/<name>
//
// nodes/ and library/ mirror the fields node and library of a GraphDef; a
// function is a directory, as the graph is the root, so nodes/ means the same
// wherever it is. A node and a scope may share a name: dense.pbtxt and dense/.
// A scope named <something>.pbtxt cannot be shown, its directory would look
// like a node. A resource has no extension, as a file of /proc, so only the
// declarations of the graph tell it from a scope. Hidden names of library/ are
// left for what a library has besides functions.

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace empiric::inner::layout {

    enum class Kind {
        kRoot, // the root of the mount
        kInfo, // .empiric/: what the mount is, one value per file
        kSnapshot, // .empiric/graph.pb
        kServer, // .empiric/server
        kLogdir, // .empiric/logdir
        kOps, // .empiric/ops/
        kOpLibrary, // .empiric/ops/<lib>/
        kOpLibraryPath, // .empiric/ops/<lib>/.library
        kOp, // .empiric/ops/<lib>/<Op>
        kLibrary, // library/
        kFunctionDir, // library/<f>/
        kFunction, // library/<f>/function.pbtxt
        kFunctionDraft, // any other file of library/<f>/, a draft of empiricd
        kScope, // a directory in nodes/ or in library/<f>/nodes/, or these two
        kNode, // a .pbtxt in them
        kResources, // resources/ or a path in it: a resource or a scope of them
    };

    // What a path means. A scope or a node is in an area: the graph, or the body of
    // a function.
    struct Location {
        // The hidden directory at the root of a mount with what the mount is, one
        // value per file, as .git/: server and logdir; the graph, and the ops.
        static constexpr char kInfo[] = ".empiric";
        // The whole graph in it.
        static constexpr char kSnapshot[] = "graph.pb";
        // The directory in it of the ops, a directory a library.
        static constexpr char kOpsDir[] = "ops";
        // The library of the ops of TensorFlow itself: it has no kLibraryPath.
        static constexpr char kTensorFlow[] = "tensorflow";
        // The file of a library of custom ops with its path. No op has such a name.
        static constexpr char kLibraryPath[] = ".library";
        // The last part of the name of the NoOp that keeps a scope: "<scope>/.keep".
        static constexpr char kKeep[] = ".keep";
        // The first line of a node file of nodes/: a comment of the text format,
        // and for the kernel the interpreter of the file, so that ./y.pbtxt runs
        // the node.
        static constexpr char kShebang[] = "#!/usr/bin/env -S empiric node run\n";
        // The file of a function in its directory, without its body.
        static constexpr char kFunctionFile[] = "function.pbtxt";

        // The meaning of `path`, relative to the root, with or without a leading
        // "/": "nodes/layer/mul.pbtxt" is the node "layer/mul". None for a path
        // outside the layout, such as "nope" or "library/f/a/b".
        static std::optional<Location> Parse(const std::string& path);

        // The path of a node relative to the root: "nodes/layer/mul.pbtxt", or
        // "library/f/nodes/mul.pbtxt" in the body of the function f.
        static std::string NodePath(const std::string& function, const std::string& name);

        // The directory of a function relative to the root: "library/f".
        static std::string FunctionPath(const std::string& function);

        // The directory of the nodes of an area relative to the root: "nodes", or
        // "library/f/nodes" for the body of the function f.
        static std::string AreaPath(const std::string& function);

        // The file name of a node: "mul.pbtxt" for "mul".
        static std::string NodeFile(const std::string& last);

        // Whether a file name is of a node: it ends in ".pbtxt". A hidden one, such
        // as ".keep.pbtxt", is a node too.
        static bool IsNodeFile(const std::string& file);

        Kind kind;
        std::string function{}; // the function of the area; "" for nodes/
        // The node, the resource, the scope, "" for the area, the draft of a
        // function, or the op.
        std::string name{};
        std::string library{}; // the library of the op, a directory of .empiric/ops/

      private:
        static constexpr char kExtension[] = ".pbtxt";

        static std::vector<std::string> Split(const std::string& path);

        // parts[from], ..., with slashes between.
        static std::string Join(const std::vector<std::string>& parts, std::size_t from);

        // A scope or a node of an area: parts[from], ... is its path there.
        static Location InArea(
            const std::string& function,
            std::vector<std::string> parts,
            std::size_t from
        );
    };

}
