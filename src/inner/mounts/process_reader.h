// The processes that serve a mount or keep it busy, as /proc shows them.
// Linux only.

#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <sys/types.h>
#include <vector>

namespace empiric::inner::mounts {

    // A process that holds a mount busy: its current directory is in it, or it
    // has a file of it open.
    struct Holder {
        pid_t pid;
        std::string name; // as /proc/<pid>/comm
        std::string what; // "its current directory is /mnt/g/nodes"
    };

    class ProcessReader {
      public:
        // The processes, but this one, that hold `dir`, as Mount::Path() gives it,
        // busy: as umount(8) says "target is busy". Those of other users, which
        // /proc does not show, are not there.
        std::vector<Holder> Holders(const std::string& dir) const;

        // The process of empiricd (by /proc/<pid>/exe) that serves `dir`, as
        // Mount::Path() gives it: one whose command line names `dir`, relative
        // paths taken from its current directory. An empiricd whose binary was
        // replaced, as by a rebuild, counts. None if it is gone, or a zombie.
        std::optional<pid_t> Daemon(const std::string& dir) const;

        // The file where the process writes its stderr, such as its log; "" if it
        // cannot be told.
        std::string Stderr(pid_t pid) const;

      private:
        // The text of a file of /proc; "" if it cannot be read, as of a process of
        // another user.
        static std::string ReadProc(const std::filesystem::path& path);

        // Whether the process exited and its parent did not wait for it yet. The
        // state is the field after the name, which ends with ")".
        static bool IsZombie(const std::filesystem::path& process);

        // The program of /proc/<pid>/exe, without the " (deleted)" that the kernel
        // adds when its file is gone.
        static std::filesystem::path Program(const std::filesystem::path& exe);
    };

}
