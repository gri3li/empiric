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

// The mount that `name` names: its target, or its source, the graph file;
// none if it names no mount of empiricd. A graph is mounted once at most
// (empiricd refuses a second), so a source names one mount.
std::optional<Mount> Resolve(const std::string& name);

// The error of a second mount of the graph of `mount`, with its hint: two
// empiricd would each save their own copy of the graph, and lose the edits of
// the other.
std::string MountedAlready(const Mount& mount);

// The logdir of a graph, the directory of the events of TensorBoard: next to
// it, its name with .events for the extension, /g/graph.pbtxt as
// /g/graph.events. Absolute, from the directory of this process.
std::string Logdir(const std::string& graph);

// The directory of the logs of a graph, of empiricd and TensorBoard: next to
// it, as its logdir, /g/graph.pbtxt as /g/graph.logs.
std::string Logs(const std::string& graph);

// A process that holds a mount busy: its current directory is in it, or it
// has a file of it open.
struct Holder {
    pid_t pid;
    std::string name; // as /proc/<pid>/comm
    std::string what; // "its current directory is /mnt/g/nodes"
};

// The processes, but this one, that hold `dir`, as Path() gives it, busy:
// as umount(8) says "target is busy". Those of other users, which /proc
// does not show, are not there.
std::vector<Holder> Holders(const std::string& dir);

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
