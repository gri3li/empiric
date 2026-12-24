// The handle of a file open for reading.

#pragma once

#include <string>

#include "cmd/empiricd/inner/files/change_runner.h"
#include "cmd/empiricd/inner/files/fuse_api.h"
#include "cmd/empiricd/inner/files/info.h"
#include "cmd/empiricd/inner/files/tree_reader.h"
#include "cmd/empiricd/inner/resources/reader.h"
#include "inner/layout/location.h"

namespace empiric::cmd::empiricd::inner::files {

    class Opener {
      public:
        // What it takes must outlive the opener.
        Opener(
            const TreeReader& reader,
            const ChangeRunner& runner,
            const resources::Reader& resources,
            const Info& info
        )
            : reader_(reader)
            , runner_(runner)
            , resources_(resources)
            , info_(info) {}

        // A handle open for reading `text`. The file is read with direct_io: the
        // kernel reads to the end of the text and not to the size of getattr,
        // which is of the graph as it is now, or 0 for a resource, as in /proc.
        // Returns 0.
        int Open(
            const char* path,
            const ::empiric::inner::layout::Location& location,
            std::string text,
            fuse_file_info* info
        ) const;

        // The value of the resource of `location`, read from the server once, for
        // this open. Returns 0 or -errno: ENODATA when the server has no value.
        int OpenResource(
            const char* path,
            const ::empiric::inner::layout::Location& location,
            fuse_file_info* info
        ) const;

      private:
        const TreeReader& reader_;
        const ChangeRunner& runner_;
        const resources::Reader& resources_;
        const Info& info_;
    };

}
