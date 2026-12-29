#include "cmd/empiricd/inner/daemon/op_library_loader.h"

#include <algorithm>
#include <filesystem>
#include <stdexcept>

#include "inner/layout/location.h"

namespace empiric::cmd::empiricd::inner::daemon {

    std::vector<files::OpLibrary> OpLibraryLoader::Load(
        const std::vector<std::string>& paths
    ) const {
        std::vector<files::OpLibrary> libraries;
        for (const std::string& given : paths) {
            // Absolute, for the clients, which load it too.
            const std::filesystem::path path = std::filesystem::absolute(given).lexically_normal();
            const std::string name = path.stem().string();
            if (name == ::empiric::inner::layout::Location::kTensorFlow) {
                throw std::runtime_error(
                    path.string() + ": the name " + name +
                    " is of the ops of TensorFlow in .empiric/ops/\nhint: rename the file"
                );
            }
            const auto same = std::find_if(
                libraries.begin(),
                libraries.end(),
                [&name](const files::OpLibrary& library) { return library.name == name; }
            );
            if (same == libraries.end()) {
                libraries.push_back({.name = name, .path = path.string(), .ops = {}});
            } else if (same->path != path.string()) {
                throw std::runtime_error(
                    path.string() + ": the name " + name + " is of " + same->path +
                    " in .empiric/ops/\nhint: rename one of the files"
                );
            }
        }
        for (files::OpLibrary& library : libraries) {
            library.ops = loader_.Load(library.path);
        }

        return libraries;
    }

}
