#include "cmd/empiricd/inner/graph/saver.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <stdexcept>
#include <unistd.h>

#include "cmd/empiricd/inner/graph/loader.h"
#include "tsl/platform/env.h"

namespace empiric::cmd::empiricd::inner::graph {

    std::optional<FileStamp> Saver::Save(
        const tensorflow::GraphDef& def,
        const std::string& path,
        const std::optional<FileStamp>& expected
    ) const {
        const std::string temporary = path + ".tmp-" + std::to_string(getpid());
        tsl::Env* env = tsl::Env::Default();
        const absl::Status status = Loader::IsText(path)
            ? tsl::WriteStringToFile(env, temporary, formatter_.Graph(def, true))
            : tsl::WriteBinaryProto(env, temporary, def);
        if (!status.ok()) {
            std::remove(temporary.c_str());
            throw std::runtime_error(std::string(status.message()));
        }
        // On the disk before it takes the place of the old one: else a crash of the
        // machine might leave an empty file under the name.
        const int fd = ::open(temporary.c_str(), O_RDONLY | O_CLOEXEC);
        const bool synced = fd >= 0 && ::fsync(fd) == 0;
        const std::string reason = synced ? "" : std::strerror(errno);
        const std::optional<FileStamp> stamp = synced ? FileStamp::Of(fd) : std::nullopt;
        if (fd >= 0) {
            ::close(fd);
        }
        if (!stamp) {
            std::remove(temporary.c_str());
            throw std::runtime_error(temporary + ": " + reason);
        }
        if (FileStamp::Of(path) != expected) {
            std::remove(temporary.c_str());

            return std::nullopt;
        }
        if (std::rename(temporary.c_str(), path.c_str()) != 0) {
            const std::string error = std::strerror(errno);
            std::remove(temporary.c_str());
            throw std::runtime_error(path + ": " + error);
        }

        return stamp;
    }

}
