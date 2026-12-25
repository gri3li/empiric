// The operation open of FUSE: a handle with the text of the file, made once.
// For reading it is the text at open(), or the value of a resource; for
// writing, the text to change.

#pragma once

#include <cerrno>
#include <fcntl.h>
#include <memory>
#include <mutex>
#include <optional>
#include <sys/stat.h>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/files/handle.h"

namespace empiric::cmd::empiricd::handlers {

    inline int Open(const char* path, fuse_file_info* info) {
        const std::optional<inner::files::Entry> entry = Container::Current().reader().Find(path);
        if (!entry) {
            return -ENOENT;
        }
        info->fh = 0;
        const std::optional<::empiric::inner::layout::Location> location =
            ::empiric::inner::layout::Location::Parse(path);
        if ((info->flags & O_ACCMODE) == O_RDONLY) {
            if (location && location->kind == ::empiric::inner::layout::Kind::kResources &&
                S_ISREG(entry->mode)) {
                return Container::Current().opener().OpenResource(path, *location, info);
            }

            // A snapshot: a change of the graph while the file is read is not in it.
            return Container::Current().opener().Open(
                path,
                location.value_or(::empiric::inner::layout::Location{}),
                entry->content,
                info
            );
        }
        if (const std::shared_ptr<inner::files::DraftStore::Draft> draft =
                Container::Current().drafts().Find(path)) {
            if (info->flags & O_TRUNC) {
                const std::lock_guard lock(draft->mutex);
                draft->text.clear();
            }
            inner::files::Handle* handle = new inner::files::Handle;
            handle->path = path;
            handle->location = location.value_or(::empiric::inner::layout::Location{});
            handle->draft = draft;
            handle->Keep(info);

            return 0;
        }
        if (!location || !inner::files::Handle::IsWritable(*location)) {
            return -EROFS;
        }
        inner::files::Handle* handle = new inner::files::Handle;
        handle->path = path;
        handle->location = *location;
        if (info->flags & O_TRUNC) {
            handle->dirty = true;
        } else {
            handle->text = entry->content;
        }
        handle->Keep(info);

        return 0;
    }

}
