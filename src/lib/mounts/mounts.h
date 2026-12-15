// The mounts of empiricd on this machine, as /proc shows them: where each is,
// its graph, and the process that serves it. Linux only.
//
// empiricd mounts with the FUSE options fsname=<graph> and subtype=empiricd,
// so /proc/self/mounts, mount(8) and df(1) show a mount of it as
//
//   /tmp/vfs.pbtxt /tmp/vfs fuse.empiricd rw,nosuid,nodev,... 0 0

#pragma once

#include <optional>
#include <string>
#include <sys/types.h>
#include <vector>

namespace empiric::mounts {

// The type of a mount of empiricd in /proc/self/mounts.
extern const char kType[];

struct Mount {
    std::string graph; // the graph file, absolute: the source of the mount
    std::string dir; // the mount point
};

// The mounts of empiricd, in the order of /proc/self/mounts. A mount whose
// empiricd died is there too, until it is unmounted.
std::vector<Mount> List();

// The mount of empiricd at `dir`, as Path() gives it; none if there is none.
std::optional<Mount> Find(const std::string& dir);

// A directory as the table of mounts names it: absolute, with no symbolic
// links, ".", ".." or "/" at the end.
std::string Path(const std::string& dir);

// The process of empiricd that serves `dir`, as Path() gives it: an empiricd
// whose command line names `dir`, relative paths taken from its current
// directory. None if it is gone, or a zombie.
std::optional<pid_t> Daemon(const std::string& dir);

// The file where the process writes its stderr, such as its log; "" if it
// cannot be told.
std::string Stderr(pid_t pid);

// The value of a FUSE option, as -o takes it: "," and "\" escaped with "\".
std::string EscapeOption(const std::string& value);

} // namespace empiric::mounts
