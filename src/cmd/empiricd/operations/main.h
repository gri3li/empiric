// The operations of FUSE of empiricd, a header each, as the table FUSE takes.
// Each gets the Container as private_data.

#pragma once

#include "cmd/empiricd/inner/files/fuse_api.h"
#include "cmd/empiricd/operations/create.h"
#include "cmd/empiricd/operations/flush.h"
#include "cmd/empiricd/operations/getattr.h"
#include "cmd/empiricd/operations/init.h"
#include "cmd/empiricd/operations/mkdir.h"
#include "cmd/empiricd/operations/open.h"
#include "cmd/empiricd/operations/read.h"
#include "cmd/empiricd/operations/readdir.h"
#include "cmd/empiricd/operations/release.h"
#include "cmd/empiricd/operations/rename.h"
#include "cmd/empiricd/operations/truncate.h"
#include "cmd/empiricd/operations/unlink.h"
#include "cmd/empiricd/operations/utimens.h"
#include "cmd/empiricd/operations/write.h"

namespace empiric::cmd::empiricd::operations {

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
    return operations;
}

} // namespace empiric::cmd::empiricd::operations
