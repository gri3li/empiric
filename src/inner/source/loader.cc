#include "inner/source/loader.h"

#include <stdexcept>

#include "tsl/platform/env.h"

namespace empiric::inner::source {

    bool Loader::IsText(const std::string& path) {
        return path.ends_with(".pbtxt");
    }

    tensorflow::GraphDef Loader::Load(const std::string& path) const {
        tsl::Env* env = tsl::Env::Default();
        if (IsText(path)) {
            std::string text;
            const absl::Status status = tsl::ReadFileToString(env, path, &text);
            if (!status.ok()) {
                throw std::runtime_error(std::string(status.message()));
            }
            try {
                return parser_.Graph(text);
            } catch (const std::invalid_argument& error) {
                throw std::runtime_error(path + ":" + error.what());
            }
        }
        // A SavedModel, saved_model.pb, is refused here too.
        tensorflow::GraphDef def;
        const absl::Status status = tsl::ReadBinaryProto(env, path, &def);
        if (!status.ok()) {
            throw std::runtime_error(
                path + ": not a GraphDef in the binary format: " + std::string(status.message())
            );
        }

        return def;
    }

}
