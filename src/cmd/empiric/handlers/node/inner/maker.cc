#include "cmd/empiric/handlers/node/inner/maker.h"

#include <CLI/CLI.hpp>
#include <cstdio>
#include <filesystem>
#include <stdexcept>

#include "tensorflow/core/framework/types.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    void Maker::Make(const std::string& file, const Settings& settings) const {
        namespace fs = std::filesystem;
        const fs::path path = fs::absolute(file).lexically_normal();
        const tensorflow::GraphDef graph = mount_reader_.ReadGraph(locator_.Locate(file).root);
        const inner::client::NodeFile located = reader_.Locate(file, graph);
        if (fs::exists(path)) {
            throw std::runtime_error(file + ": the node exists; empiric node ch changes it");
        }
        const std::vector<fs::path> missing = writer_.MissingScopes(path);
        if (!missing.empty() && !settings.mkdir) {
            throw std::runtime_error(
                file + ": no scope " + fs::path(file).parent_path().string() + "; --mkdir makes it"
            );
        }
        tensorflow::NodeDef def;
        def.set_name(located.location.name);
        def.set_op(settings.op);
        for (const std::string& input : settings.inputs) {
            def.add_input(input);
        }
        def.set_device(settings.device);
        if (!settings.comment.empty()) {
            editor_.SetComment(def, settings.comment);
        }
        editor_.ResolveBodyInputs(def, located, graph);
        // An op TensorFlow does not know is refused as a node is, not as
        // a command line.
        const tensorflow::OpDef op_def = op_defs_.Read(settings.op, graph);
        tensorflow::DataType guessed = tensorflow::DT_INVALID;
        try {
            guessed = attrs_.Set(def, op_def, settings.attrs);
        } catch (const std::invalid_argument& error) {
            throw CLI::ValidationError("--attr", error.what());
        }
        if (!located.location.function.empty()) {
            bodies_.Infer(def, op_def, graph, located.location.function);
        }
        const std::string text = writer_.Text(located, graph, def, settings.dry_run);
        if (settings.dry_run) {
            std::fputs(text.c_str(), stdout);
        } else {
            writer_.WriteInScopes(missing, path, text);
        }
        if (guessed == tensorflow::DT_INT32) {
            // As Python does, and a trap for a graph of floats.
            logger_.Note(
                located.location.name +
                " is int32, guessed from the value\nhint: --attr dtype=float makes it float"
            );
        }
    }

}
