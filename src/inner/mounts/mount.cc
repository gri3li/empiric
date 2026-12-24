#include "inner/mounts/mount.h"

#include <system_error>

namespace empiric::inner::mounts {

    std::string Mount::Path(const std::string& dir) {
        std::error_code error;
        // Symbolic links resolved, as the kernel resolves them for the table; a
        // mount whose empiricd died cannot be looked into, so its path stays as
        // given.
        const std::filesystem::path canonical = std::filesystem::canonical(dir, error);

        return error ? Normal(std::filesystem::absolute(dir)).string() : canonical.string();
    }

    std::string Mount::Logdir(const std::string& graph) {
        return Normal(std::filesystem::absolute(graph)).replace_extension(".events").string();
    }

    std::string Mount::Logs(const std::string& graph) {
        return Normal(std::filesystem::absolute(graph)).replace_extension(".logs").string();
    }

    std::filesystem::path Mount::Normal(const std::filesystem::path& path) {
        std::filesystem::path normal = path.lexically_normal();
        if (!normal.has_filename() && normal.has_relative_path()) {
            normal = normal.parent_path();
        }

        return normal;
    }

    std::string Mount::AlreadyMounted() const {
        return graph + " is mounted at " + dir +
            " already: two empiricd would overwrite each other's saves\nhint: use " + dir +
            ", stop it with empiric mount down " + dir + ", or mount a copy of the graph";
    }

}
