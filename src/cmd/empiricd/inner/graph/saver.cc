#include "cmd/empiricd/inner/graph/saver.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <unistd.h>

#include "cmd/empiricd/inner/graph/loader.h"
#include "inner/layout/location.h"
#include "tsl/platform/env.h"

namespace empiric::cmd::empiricd::inner::graph {

    tensorflow::GraphDef Saver::Persistent(const tensorflow::GraphDef& def) {
        tensorflow::GraphDef kept = def;
        kept.clear_node();
        for (const tensorflow::NodeDef& node : def.node()) {
            if (!::empiric::inner::layout::Location::IsTemporary(node.name())) {
                *kept.add_node() = node;
            }
        }

        return kept;
    }

    void Saver::Save(const tensorflow::GraphDef& def, const std::string& path) const {
        const std::string temporary = path + ".tmp-" + std::to_string(getpid());
        tsl::Env* env = tsl::Env::Default();
        const absl::Status status = Loader::IsText(path)
            ? tsl::WriteStringToFile(env, temporary, formatter_.Graph(def, true))
            : tsl::WriteBinaryProto(env, temporary, def);
        if (!status.ok()) {
            std::remove(temporary.c_str());
            throw std::runtime_error(std::string(status.message()));
        }
        if (std::rename(temporary.c_str(), path.c_str()) != 0) {
            const std::string error = std::strerror(errno);
            std::remove(temporary.c_str());
            throw std::runtime_error(path + ": " + error);
        }
    }

}
