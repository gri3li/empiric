// The operation init of FUSE: how the kernel caches and opens the files.

#pragma once

#include "cmd/empiricd/inner/files/fuse_api.h"

namespace empiric::cmd::empiricd::handlers {

    inline void* Init(fuse_conn_info* conn, fuse_config* config) {
        // The text of a file is made from the graph and changes with it, and a
        // committed node reads back other than written (with all its attributes):
        // so no cache of data, attributes or names.
        config->direct_io = 1;
        config->attr_timeout = 0;
        config->entry_timeout = 0;
        config->negative_timeout = 0;
        // unlink() of an open file removes the node, with no hidden rename.
        config->hard_remove = 1;
        // O_TRUNC comes with open(), not as a truncate() of the node before it,
        // which would commit an empty node.
        if (conn->capable & FUSE_CAP_ATOMIC_O_TRUNC) {
            conn->want |= FUSE_CAP_ATOMIC_O_TRUNC;
        }

        return fuse_get_context()->private_data;
    }

}
