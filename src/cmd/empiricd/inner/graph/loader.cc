#include "cmd/empiricd/inner/graph/loader.h"

#include <stdexcept>
#include <sys/stat.h>

#include "tsl/platform/env.h"

namespace empiric::cmd::empiricd::inner::graph {

    bool Loader::IsText(const std::string& path) {
        return path.ends_with(".pbtxt");
    }

    void Loader::Load(Graph& graph, const std::string& path) const {
        tsl::Env* env = tsl::Env::Default();
        if (IsText(path)) {
            // As graph.pbtxt: the comments of the nodes are lines of #.
            std::string text;
            const absl::Status status = tsl::ReadFileToString(env, path, &text);
            if (!status.ok()) {
                throw std::runtime_error(std::string(status.message()));
            }
            try {
                graph.def = parser_.Graph(text);
            } catch (const std::invalid_argument& error) {
                throw std::runtime_error(path + ":" + error.what());
            }
        } else {
            // A SavedModel, saved_model.pb, is refused here too.
            const absl::Status status = tsl::ReadBinaryProto(env, path, &graph.def);
            if (!status.ok()) {
                throw std::runtime_error(
                    path + ": not a GraphDef in the binary format: " + std::string(status.message())
                );
            }
        }
        struct stat st{};
        if (::stat(path.c_str(), &st) == 0) {
            graph.loaded = static_cast<int64_t>(st.st_mtim.tv_sec) * 1'000'000'000 +
                st.st_mtim.tv_nsec;
        }
        graph.changed = graph.loaded;
        graph.Reindex();
    }

}
