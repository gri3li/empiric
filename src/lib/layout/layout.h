// The layout of the tree of a mount: what a path means, and the path of a node.
// Only the text of paths: whether a node or a scope exists is the graph's.
//
//   graph.pbtxt                  the whole GraphDef
//   server                       the address of the server, grpc://localhost:<port>
//   nodes/<scope>/<name>.pbtxt   the node <scope>/<name>; a directory is a scope
//   nodes/<scope>/.keep.pbtxt    the NoOp that mkdir makes, so the scope exists
//   nodes/tmp/<name>.pbtxt       a temporary node tmp/<name>: never saved
//   library/<f>/function.pbtxt   the function f, without its body
//   library/<f>/nodes/...        the nodes of its body, as in nodes/
//   resources/<scope>/<name>     the value of the resource <scope>/<name>

#pragma once

#include <optional>
#include <string>

namespace empiric::layout {

enum class Kind {
    kRoot, // the root of the mount
    kGraph, // graph.pbtxt
    kInfo, // .empiric/: what the mount is, one value per file
    kServer, // .empiric/server
    kLogdir, // .empiric/logdir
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
    Kind kind;
    std::string function{}; // the function of the area; "" for nodes/
    std::string name{}; // the node, the resource, or the scope: "" for the area
};

// The meaning of `path`, relative to the root, with or without a leading "/":
// "nodes/layer/mul.pbtxt" is the node "layer/mul". None for a path outside the
// layout, such as "nope" or "library/f/f.txt".
std::optional<Location> Parse(const std::string& path);

// The path of a node relative to the root: "nodes/layer/mul.pbtxt", or
// "library/f/nodes/mul.pbtxt" in the body of the function f.
std::string NodePath(const std::string& function, const std::string& name);

// The directory of a function relative to the root: "library/f".
std::string FunctionPath(const std::string& function);

// The directory of the nodes of an area relative to the root: "nodes", or
// "library/f/nodes" for the body of the function f.
std::string AreaPath(const std::string& function);

// The file of a function in its directory, without its body.
extern const char kFunctionFile[];

// The first line of a node file of nodes/: a comment of the text format, and
// for the kernel the interpreter of the file, so that ./y.pbtxt runs the node.
extern const char kShebang[];

// The file name of a node: "mul.pbtxt" for "mul".
std::string NodeFile(const std::string& last);

// The hidden directory at the root of a mount with what the mount is, one
// value per file: server, the address of its server; logdir, the directory of
// its events of TensorBoard.
extern const char kInfo[];

// The last part of the name of the NoOp that keeps a scope: "<scope>/.keep".
extern const char kKeep[];

// Whether a file name is of a node: it ends in ".pbtxt". A hidden one, such
// as ".keep.pbtxt", is a node too.
bool IsNodeFile(const std::string& file);

// The scope of the temporary nodes, nodes/tmp/: there always, and its nodes
// live as long as the mount, never saved to the file of the graph.
extern const char kTemporary[];

// Whether `name` is the scope of the temporary nodes or a node or a scope in
// it: "tmp", "tmp/x", "tmp/a/b"; not "tmpx".
bool IsTemporary(const std::string& name);

} // namespace empiric::layout
