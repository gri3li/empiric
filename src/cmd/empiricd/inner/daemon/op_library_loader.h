// The libraries of --op-library at the start of empiricd: each is loaded and
// gets its name in .empiric/ops/, that of its file without the extension.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiricd/inner/files/info.h"
#include "inner/op/library_loader.h"

namespace empiric::cmd::empiricd::inner::daemon {

    class OpLibraryLoader {
      public:
        // `loader` must outlive it.
        explicit OpLibraryLoader(const ::empiric::inner::op::LibraryLoader& loader)
            : loader_(loader) {}

        // Loads the libraries at `paths`, one given twice once. Throws
        // std::runtime_error("<path>: ...") for one that cannot be loaded, and,
        // before any is, for one whose name another has or TensorFlow itself.
        std::vector<files::OpLibrary> Load(const std::vector<std::string>& paths) const;

      private:
        const ::empiric::inner::op::LibraryLoader& loader_;
    };

}
