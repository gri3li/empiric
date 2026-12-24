#include "cmd/empiric/handlers/board/inner/graph_reader.h"

#include <algorithm>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <system_error>
#include <vector>

#include "inner/mounts/mount.h"

namespace empiric::cmd::empiric::handlers::board {

    std::string GraphReader::OfLogdir(const std::string& logdir) const {
        for (const ::empiric::inner::mounts::Mount& mount : mounts_.List()) {
            if (::empiric::inner::mounts::Mount::Logdir(mount.graph) == logdir) {
                return mount.graph;
            }
        }
        std::vector<std::string> graphs;
        std::error_code error;
        for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(
                 std::filesystem::path(logdir).parent_path(),
                 error
             )) {
            if (entry.is_regular_file(error) &&
                ::empiric::inner::mounts::Mount::Logdir(entry.path()) == logdir) {
                graphs.push_back(entry.path().string());
            }
        }
        std::sort(graphs.begin(), graphs.end());

        return graphs.empty() ? "" : graphs.front();
    }

    std::string GraphReader::Of(const std::string& name) const {
        if (const std::optional<::empiric::inner::mounts::Mount> mount = mounts_.Resolve(name)) {
            return mount->graph;
        }
        std::error_code error;
        if (std::filesystem::is_directory(name, error)) {
            throw std::runtime_error(
                ::empiric::inner::mounts::Mount::Path(name) +
                ": no mount of empiricd; name its graph, as the logdir is next to it"
            );
        }

        return ::empiric::inner::mounts::Mount::Path(name);
    }

    std::string GraphReader::Logdir(const std::string& name) const {
        return ::empiric::inner::mounts::Mount::Logdir(Of(name));
    }

    std::string GraphReader::NoBoard(const std::string& name) const {
        return ::empiric::inner::mounts::Mount::Path(name) + ": no board of tensorboard";
    }

}
