// The layout of the tree of a mount: what a path means, and the path of a node.
// Shared by empiricd and empiric. Only the text of paths: whether a node, a
// scope or a function exists is for the one that has the graph.
//
//   graph.pbtxt                  the whole GraphDef
//   .empiric/server              the address of the server, grpc://localhost:<port>
//   .empiric/logdir              the directory of the events of TensorBoard
//   .empiric/op-libraries        the libraries of custom ops, a path a line
//   nodes/<scope>/<name>.pbtxt   the node <scope>/<name>; a directory is a scope
//   nodes/<scope>/.keep.pbtxt    the NoOp that mkdir makes, so the scope exists
//   nodes/tmp/<name>.pbtxt       a temporary node tmp/<name>: never saved
//   library/<f>/function.pbtxt   the function f, without its body
//   library/<f>/nodes/...        the nodes of its body, as in nodes/
//   nodes/<scope>/<other>        a draft of empiricd, such as y.pbtxt~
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
        kGraph, // graph.pbtxt
        kInfo, // .empiric/: what the mount is, one value per file
        kServer, // .empiric/server
        kLogdir, // .empiric/logdir
        kOpLibraries, // .empiric/op-libraries
        kLibrary, // library/
        kFunctionDir, // library/<f>/
        kFunction, // library/<f>/function.pbtxt
        kScope, // a directory in nodes/ or in library/<f>/nodes/, or these two
        kNode, // a .pbtxt in them
        kResources, // resources/ or a path in it: a resource or a scope of them
    };

    // What a path means. A scope or a node is in an area: the graph, or the body of
    // a function.
    struct Location {
        // The hidden directory at the root of a mount with what the mount is, one
        // value per file, as .git/: server, logdir and op-libraries.
        static constexpr char kInfo[] = ".empiric";
        // The last part of the name of the NoOp that keeps a scope: "<scope>/.keep".
        static constexpr char kKeep[] = ".keep";
        // The scope of the temporary nodes, nodes/tmp/: there always, and its nodes
        // live as long as the mount, never saved to the file of the graph.
        static constexpr char kTemporary[] = "tmp";
        // The first line of a node file of nodes/: a comment of the text format,
        // and for the kernel the interpreter of the file, so that ./y.pbtxt runs
        // the node. A first line of "#!" is never the comment of a node.
        static constexpr char kShebang[] = "#!/usr/bin/env -S empiric node run\n";
        // The file of a function in its directory, without its body.
        static constexpr char kFunctionFile[] = "function.pbtxt";

        // The meaning of `path`, relative to the root, with or without a leading
        // "/": "nodes/layer/mul.pbtxt" is the node "layer/mul". None for a path
        // outside the layout, such as "nope" or "library/f/f.txt".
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

        // Whether `name` is the scope of the temporary nodes or a node or a scope
        // in it: "tmp", "tmp/x", "tmp/a/b"; not "tmpx".
        static bool IsTemporary(const std::string& name);

        Kind kind;
        std::string function{}; // the function of the area; "" for nodes/
        std::string name{}; // the node, the resource, or the scope: "" for the area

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
