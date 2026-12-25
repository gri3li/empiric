// The operations chmod and chown of FUSE, which sed -i and editors call on the
// file they write beside a node.

#pragma once

#include <cerrno>
#include <sys/types.h>

#include "cmd/empiricd/container.h"

namespace empiric::cmd::empiricd::handlers {

    // A draft says yes and keeps neither: every draft has the rights of a new
    // file. The rest of the tree has its own, ENOSYS.
    inline int ChMod(const char* path, mode_t, fuse_file_info*) {
        return Container::Current().drafts().Find(path) ? 0 : -ENOSYS;
    }

    inline int ChOwn(const char* path, uid_t, gid_t, fuse_file_info*) {
        return Container::Current().drafts().Find(path) ? 0 : -ENOSYS;
    }

}
