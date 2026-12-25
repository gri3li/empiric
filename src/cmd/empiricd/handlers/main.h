// The operations of FUSE of empiricd, a header each, as the table FUSE takes.
// Each gets the Container as private_data.

#pragma once

#include "cmd/empiricd/handlers/chmod.h"
#include "cmd/empiricd/handlers/create.h"
#include "cmd/empiricd/handlers/flush.h"
#include "cmd/empiricd/handlers/getattr.h"
#include "cmd/empiricd/handlers/init.h"
#include "cmd/empiricd/handlers/mkdir.h"
#include "cmd/empiricd/handlers/open.h"
#include "cmd/empiricd/handlers/read.h"
#include "cmd/empiricd/handlers/readdir.h"
#include "cmd/empiricd/handlers/release.h"
#include "cmd/empiricd/handlers/rename.h"
#include "cmd/empiricd/handlers/truncate.h"
#include "cmd/empiricd/handlers/unlink.h"
#include "cmd/empiricd/handlers/utimens.h"
#include "cmd/empiricd/handlers/write.h"
#include "cmd/empiricd/inner/files/fuse_api.h"

namespace empiric::cmd::empiricd::handlers {

    inline fuse_operations Main() {
        fuse_operations operations{};
        operations.init = Init;
        operations.getattr = GetAttr;
        operations.read = Read;
        operations.readdir = ReadDir;
        operations.create = Create;
        operations.open = Open;
        operations.write = Write;
        operations.truncate = Truncate;
        operations.flush = Flush;
        operations.fsync = FSync;
        operations.release = Release;
        operations.unlink = Unlink;
        operations.mkdir = MkDir;
        operations.rmdir = RmDir;
        operations.rename = Rename;
        operations.utimens = UTimeNs;
        operations.chmod = ChMod;
        operations.chown = ChOwn;

        return operations;
    }

}
