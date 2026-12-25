// The operation truncate of FUSE: of an open file, or of a node at once.

#pragma once

#include <cerrno>
#include <memory>
#include <mutex>
#include <optional>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/files/handle.h"

namespace empiric::cmd::empiricd::handlers {

    inline int Truncate(const char* path, off_t size, fuse_file_info* info) {
        inner::files::Handle* handle_of = info ? inner::files::Handle::Of(info) : nullptr;
        if (const std::shared_ptr<inner::files::DraftStore::Draft> draft = handle_of
                ? handle_of->draft
                : Container::Current().drafts().Find(path)) {
            if (static_cast<size_t>(size) > inner::files::DraftStore::kMaxSize) {
                return -EFBIG;
            }
            const std::lock_guard lock(draft->mutex);
            draft->text.resize(static_cast<size_t>(size));

            return 0;
        }
        if (inner::files::Handle* handle = handle_of) {
            const std::lock_guard lock(handle->mutex);
            handle->text.resize(static_cast<size_t>(size));
            handle->dirty = true;
            handle->written = true;

            return 0;
        }
        // A file not open, as with `truncate -s`: its text, cut, is committed.
        const Container& container = Container::Current();
        const std::optional<inner::files::Entry> entry = container.reader().Find(path);
        const std::optional<::empiric::inner::layout::Location> location =
            ::empiric::inner::layout::Location::Parse(path);
        if (!entry || !location) {
            return -ENOENT;
        }
        if (!inner::files::Handle::IsWritable(*location)) {
            return -EROFS;
        }
        inner::files::Handle handle;
        handle.path = path;
        handle.location = *location;
        handle.text = entry->content;
        handle.text.resize(static_cast<size_t>(size));
        handle.dirty = true;

        return container.committer().Commit(handle);
    }

}
