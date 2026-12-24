// A mount of empiricd: its graph and its directory.

#pragma once

#include <filesystem>
#include <string>

namespace empiric::inner::mounts {

    struct Mount {
        // The type of a mount of empiricd in /proc/self/mounts: it mounts with the
        // FUSE options fsname=<graph> and subtype=empiricd, so mount(8) and df(1)
        // show it the same way.
        static constexpr char kType[] = "fuse.empiricd";

        // A directory as the table of mounts names it: absolute, with no symbolic
        // links, ".", ".." or "/" at the end. One of a mount whose empiricd died
        // cannot be looked into, so it stays as given.
        static std::string Path(const std::string& dir);

        // The logdir of a graph, the directory of the events of TensorBoard: next
        // to it, its name with .events for the extension, /g/graph.pbtxt as
        // /g/graph.events, mounted or not. Absolute, from the directory of this
        // process.
        static std::string Logdir(const std::string& graph);

        // The directory of the logs of a graph, of empiricd and TensorBoard: next
        // to it, as its logdir, /g/graph.pbtxt as /g/graph.logs.
        static std::string Logs(const std::string& graph);

        // A path without "." and "..", nor "/" at the end: "/tmp/vfs/" is
        // "/tmp/vfs".
        static std::filesystem::path Normal(const std::filesystem::path& path);

        // The error of a second mount of this graph, with its hint: two empiricd
        // would each save their own copy of it, and lose the edits of the other.
        std::string AlreadyMounted() const;

        std::string graph; // the graph file, absolute: the source of the mount
        std::string dir; // the mount point
    };

}
