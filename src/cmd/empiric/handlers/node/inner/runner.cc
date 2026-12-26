#include "cmd/empiric/handlers/node/inner/runner.h"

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
        std::set<std::string> run = OutputNodes(settings);
        run.insert(node.location.name);
        const std::set<std::string> given = InputNodes(settings);
        // A node with a value given is in the session too, needed or not.
        std::set<std::string> named = run;
        named.insert(given.begin(), given.end());
        tensorflow::GraphDef part = parts_.Extract(def, named);
        completer_.Complete(part);
        // Before TensorFlow makes its threads, which take the mask.
        signals_.Block();
        const std::string server = mount_reader_.Server(node.root);
        logger_.Info("run " + node.location.name + " on " + server);
        const RunSession session(part, server);
        signals_.Watch(session.handle());

        RunOutputs outputs = outputs_.Parse(session, node.location.name, settings.outputs);
        const RunInputs inputs = inputs_.Read(session, settings.inputs);
        if (!settings.debug.empty()) {
            debugger_.Add(session, part, node.root, inputs, settings.debug, outputs);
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
            // Of the whole graph: what sets a variable is not in the part.
            const std::string hint =
                hints_.Build(error.what(), def, {run.begin(), run.end()}, given);
            if (hint.empty()) {
                throw;
            }
            throw ::empiric::inner::tf::Error(std::string(error.what()) + "\n" + hint);
        }
        printer_.Print(outputs, fetches, results, settings.stat);
    }

    std::set<std::string> Runner::OutputNodes(const Settings& settings) const {
        std::set<std::string> names;
        for (const std::string& output : settings.outputs) {
            names.insert(::empiric::inner::definition::Input::Node(outputs_.Split(output).first));
        }

        return names;
    }

    std::set<std::string> Runner::InputNodes(const Settings& settings) {
        std::set<std::string> names;
        for (const std::string& input : settings.inputs) {
            names.insert(
                ::empiric::inner::definition::Input::Node(input.substr(0, input.find('=')))
            );
        }

        return names;
    }

}
