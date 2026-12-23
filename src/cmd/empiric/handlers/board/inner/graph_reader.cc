#include "cmd/empiric/handlers/board/inner/graph_reader.h"

#include <algorithm>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <system_error>
#include <vector>

#include "mounts/mounts.h"

namespace empiric::cmd::empiric::handlers::board {

std::string GraphReader::OfLogdir(const std::string& logdir) const {
    for (const mounts::Mount& mount : mounts::List()) {
        if (mounts::Logdir(mount.graph) == logdir) {
            return mount.graph;
        }
    }
    std::vector<std::string> graphs;
    std::error_code error;
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(std::filesystem::path(logdir).parent_path(), error)) {
        if (entry.is_regular_file(error) && mounts::Logdir(entry.path()) == logdir) {
            graphs.push_back(entry.path().string());
        }
    }
    std::sort(graphs.begin(), graphs.end());
    return graphs.empty() ? "" : graphs.front();
}

std::string GraphReader::Of(const std::string& name) const {
    if (const std::optional<mounts::Mount> mount = mounts::Resolve(name)) {
        return mount->graph;
    }
    std::error_code error;
    if (std::filesystem::is_directory(name, error)) {
        throw std::runtime_error(
            mounts::Path(name) +
            ": no mount of empiricd; name its graph, as the logdir is next to it"
        );
    }
    return mounts::Path(name);
}

std::string GraphReader::Logdir(const std::string& name) const {
    return mounts::Logdir(Of(name));
}

std::string GraphReader::NoBoard(const std::string& name) const {
    return mounts::Path(name) + ": no board of tensorboard";
}

} // namespace empiric::cmd::empiric::handlers::board
