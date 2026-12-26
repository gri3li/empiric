// Where the root of a mount is, and what a path is in it. The root is the
// nearest directory above with .empiric/, as git finds .git/: only a mount has
// it, while graph.pbtxt and nodes/ may belong to a copy, or to a project of its
// own.

#pragma once

#include <filesystem>
#include <initializer_list>
#include <optional>
#include <string>

#include "cmd/empiric/inner/client/node_file.h"
#include "inner/layout/location.h"

namespace empiric::cmd::empiric::inner::client {

    class Locator {
      public:
        // The node of the node file `file`. Throws std::runtime_error when it is
        // not one of a mount.
        NodeFile Locate(const std::filesystem::path& file) const;

        // A function of a mount, as a command names it: by a path of library/, such
        // as library/f or library/f/function.pbtxt, or by its name alone, f, in the
        // mount of the current directory. A location of kind kFunctionDir, whether
        // the function exists or not: that is for the graph to tell. Throws
        // std::runtime_error out of a mount.
        NodeFile LocateFunction(const std::string& function) const;

        // The root of the mount that `path` is in, or is. Throws
        // std::runtime_error out of a mount, or if there is no such path.
        std::filesystem::path LocateRoot(const std::filesystem::path& path) const;

        // As Locate(), for a node file or a directory of nodes: nodes/ or a scope
        // in it or in library/<f>/nodes/, a location of kind kScope.
        NodeFile LocateNodes(const std::filesystem::path& path) const;

      private:
        // Whether `dir` is the root of a mount.
        static bool IsRoot(const std::filesystem::path& dir);

        // The root of the mount above `path` and the location of `path` there, if
        // it is of a kind of `kinds`.
        static std::optional<NodeFile> Find(
            const std::filesystem::path& path,
            std::initializer_list<::empiric::inner::layout::Kind> kinds
        );
    };

}
