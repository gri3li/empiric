// The mounts of empiricd on this machine, as /proc/self/mounts shows them:
// those of the current user, in the mount namespace of the process. Nothing of
// our own is kept, such as a pid file. Linux only.

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "inner/mounts/mount.h"

namespace empiric::inner::mounts {

    class Registry {
      public:
        // In the order of /proc/self/mounts. A mount whose empiricd died is there
        // too, until it is unmounted.
        std::vector<Mount> List() const;

        // The mount at `dir`, as Mount::Path() gives it; none if there is none.
        std::optional<Mount> Find(const std::string& dir) const;

        // The mount that `name` names: its target, or its source, the graph file;
        // none if it names none. A graph is mounted once at most (empiricd refuses
        // a second), so a source names one mount.
        std::optional<Mount> Resolve(const std::string& name) const;

      private:
        // A field of /proc/self/mounts: a space, a tab, a newline and "\" are in
        // octal there, "\040".
        static std::string Unescape(const std::string& field);
    };

}
