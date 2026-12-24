#include "cmd/empiricd/inner/files/opener.h"

#include <cerrno>
#include <optional>
#include <utility>

#include "cmd/empiricd/inner/files/handle.h"

namespace empiric::cmd::empiricd::inner::files {

    int Opener::Open(
        const char* path,
        const ::empiric::inner::layout::Location& location,
        std::string text,
        fuse_file_info* info
    ) const {
        Handle* handle = new Handle;
        handle->path = path;
        handle->location = location;
        handle->text = std::move(text);
        handle->reading = true;
        handle->Keep(info);
        info->direct_io = 1;

        return 0;
    }

    int Opener::OpenResource(
        const char* path,
        const ::empiric::inner::layout::Location& location,
        fuse_file_info* info
    ) const {
        const std::optional<tensorflow::NodeDef> declaration = reader_.Declaration(location.name);
        if (!declaration) {
            return -ENOENT;
        }
        std::optional<std::string> value;
        const int code = runner_.Run("read", path, [&] {
            value = resources_.Read(info_.server, location.name, *declaration);
        });
        if (code != 0) {
            return code;
        }
        if (!value) {
            return -ENODATA;
        }

        return Open(path, location, std::move(*value), info);
    }

}
