#include "cmd/empiric/handlers/node/inner/runner.h"

#include <set>
#include <stdexcept>

#include "inner/definition/input.h"
#include "inner/tensor/tensor.h"
#include "inner/tf/status.h"
#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    void Runner::Run(const std::string& file, const Settings& settings) const {
        const inner::client::NodeFile node = locator_.Locate(file);
        if (!node.location.function.empty()) {
            throw std::runtime_error(file + ": a node of a function is not run alone");
        }
        const tensorflow::GraphDef def = mount_reader_.ReadGraph(node.root);
        // Before TensorFlow makes its threads, which take the mask.
        signals_.Block();
        const std::string server = mount_reader_.Server(node.root);
        logger_.Info("run " + node.location.name + " on " + server);
        const RunSession session(def, server);
        signals_.Watch(session.handle());

        RunOutputs outputs = outputs_.Parse(session, node.location.name, settings.outputs);
        const RunInputs inputs = inputs_.Read(session, settings.inputs);
        if (!settings.debug.empty()) {
            debugger_.Add(session, def, node.root, inputs, settings.debug, outputs);
        }
        const RunFetches fetches = stats_.Build(session, settings.stat, outputs);
        std::vector<TF_Tensor*> raw;
        raw.reserve(inputs.values.size());
        for (const ::empiric::inner::tensor::Tensor& value : inputs.values) {
            raw.push_back(value.get());
        }

        std::vector<::empiric::inner::tensor::Tensor> results;
        try {
            results = session.Run(inputs.fed, raw, fetches.asked, outputs.targets);
        } catch (const ::empiric::inner::tf::Error& error) {
            std::vector<std::string> starts = {node.location.name};
            for (const std::string& output : settings.outputs) {
                const std::string name = outputs_.Split(output).first;
                starts.push_back(
                    ::empiric::inner::definition::Input::Node(
                        name.starts_with('^') ? name.substr(1) : name
                    )
                );
            }
            std::set<std::string> given;
            for (const std::string& input : settings.inputs) {
                given.insert(
                    ::empiric::inner::definition::Input::Node(input.substr(0, input.find('=')))
                );
            }
            const std::string hint = hints_.Build(error.what(), def, starts, given);
            if (hint.empty()) {
                throw;
            }
            throw ::empiric::inner::tf::Error(std::string(error.what()) + "\n" + hint);
        }
        printer_.Print(outputs, fetches, results, settings.stat);
    }

}
