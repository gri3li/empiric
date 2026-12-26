#include "cmd/empiric/inner/graph/checker.h"

#include <charconv>
#include <cstddef>
#include <map>
#include <optional>
#include <utility>

#include "inner/definition/area.h"
#include "inner/definition/checked.h"
#include "inner/definition/input.h"
#include "inner/definition/validator.h"
#include "inner/tf/status.h"
#include "tensorflow/core/framework/function.h"
#include "tensorflow/core/framework/node_def_util.h"
#include "tensorflow/core/framework/op.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::cmd::empiric::inner::graph {

    using ::empiric::inner::definition::Area;
    using ::empiric::inner::definition::Input;
    using tensorflow::DataType;
    using tensorflow::NodeDef;
    using tensorflow::OpDef;

    class Checker::Nodes {
      public:
        // `area` is of the function `function`, "" for the graph. What it takes
        // must outlive it, and so must `problems`, where it adds what it finds.
        Nodes(
            const Area& area,
            std::string function,
            const tensorflow::FunctionLibraryDefinition& ops,
            const ::empiric::inner::definition::NodeChecker& node_checker,
            std::vector<Problem>& problems
        )
            : area_(area)
            , function_(std::move(function))
            , ops_(ops)
            , node_checker_(node_checker)
            , problems_(problems) {
            for (NodeDef& node : *area_.nodes) {
                const OpDef* op = Op(node);
                if (op) {
                    // As TensorFlow does when it takes the node.
                    tensorflow::AddDefaultsToNodeDef(*op, &node);
                }
                outputs_[node.name()] = OutputsOf(node, op);
            }
            if (area_.function) {
                for (const OpDef::ArgDef& arg : area_.function->signature().input_arg()) {
                    const bool one = arg.number_attr().empty() && arg.type_list_attr().empty();
                    arguments_[arg.name()] = one ? arg.type() : tensorflow::DT_INVALID;
                }
            }
        }

        void Check() {
            for (const NodeDef& node : *area_.nodes) {
                CheckNode(node);
            }
            for (const std::string& name : area_.Returned()) {
                if (!outputs_.contains(name)) {
                    Add("", "ret: no node " + name);
                }
            }
        }

      private:
        // The outputs of a node; not known for one that is broken itself.
        struct Outputs {
            bool known = false;
            tensorflow::DataTypeVector types{};
            tensorflow::NameRangeMap ranges{}; // of each output arg in `types`
        };

        const OpDef* Op(const NodeDef& node) const {
            const OpDef* op = nullptr;

            return ops_.LookUpOpDef(node.op(), &op).ok() ? op : nullptr;
        }

        static Outputs OutputsOf(const NodeDef& node, const OpDef* op) {
            Outputs outputs;
            tensorflow::NameRangeMap inputs;
            outputs.known = op && tensorflow::OutputTypesForNode(node, *op, &outputs.types).ok() &&
                tensorflow::NameRangesForNode(
                    tensorflow::AttrSlice(node),
                    *op,
                    &inputs,
                    &outputs.ranges
                )
                    .ok();

            return outputs;
        }

        void Add(const std::string& node, const std::string& message, bool own = false) {
            const auto same = [&](const Problem& problem) {
                return problem.function == function_ && problem.node == node &&
                    problem.message == message;
            };
            // A node that takes one output twice has one problem with it. Those of a
            // node come together, so the last one is enough.
            if (problems_.empty() || !same(problems_.back())) {
                problems_.push_back({function_, node, message, own});
            }
        }

        void CheckNode(const NodeDef& node) {
            for (const std::string& name : area_.Referred(node)) {
                // ^x of an argument x too, though it is no input of its value.
                if (!outputs_.contains(name) && !arguments_.contains(name)) {
                    Add(node.name(), "no node " + name);
                }
            }
            for (const auto& [key, value] : node.attr()) {
                ::empiric::inner::definition::Validator::Functions(
                    value,
                    [&](const std::string& function) {
                        const OpDef* called = nullptr;
                        if (!ops_.LookUpOpDef(function, &called).ok()) {
                            std::string message = key;
                            message.append(": no function ").append(function);
                            message.append("; empiric fn mk makes it");
                            Add(node.name(), message);
                        }
                    }
                );
            }
            const std::vector<std::string> wrong = node_checker_.Check(
                node,
                ops_,
                area_.function != nullptr
            );
            for (const std::string& message : wrong) {
                Add(node.name(), message, true);
            }
            if (!wrong.empty()) {
                return;
            }
            std::vector<std::string> data;
            std::vector<DataType> types;
            for (const std::string& input : node.input()) {
                if (!input.starts_with('^')) {
                    data.push_back(input);
                    types.push_back(InputType(node, input));
                }
            }
            // Not known in a function with attributes of its own, nor while an input
            // that tells an attribute is broken.
            tensorflow::DataTypeVector wanted;
            if (!tensorflow::InputTypesForNode(node, *Op(node), &wanted).ok() ||
                wanted.size() != types.size()) {
                return;
            }
            for (size_t i = 0; i < types.size(); ++i) {
                if (types[i] != tensorflow::DT_INVALID &&
                    !tensorflow::TypesCompatible(wanted[i], types[i])) {
                    Add(node.name(),
                        "takes " + data[i] + " as " + tensorflow::DataTypeString(wanted[i]) +
                            ", it is " + tensorflow::DataTypeString(types[i]));
                }
            }
        }

        // The type of an input of `node`; DT_INVALID when it is not known. An
        // output that its node has not got is a problem of `node`.
        DataType InputType(const NodeDef& node, const std::string& input) {
            const std::string name = Input::Node(input);
            if (area_.IsArgument(input)) {
                return arguments_.at(name);
            }
            const auto it = outputs_.find(name);
            if (it == outputs_.end() || !it->second.known) {
                return tensorflow::DT_INVALID;
            }
            const std::optional<size_t> index = Index(it->second, input.substr(name.size()));
            if (index && *index < it->second.types.size()) {
                return it->second.types[*index];
            }
            Add(node.name(), "no output " + input);

            return tensorflow::DT_INVALID;
        }

        // The index of an output among all: `rest` is "" or ":1" in the graph, and
        // ":z:0", by the name of the arg, in a body.
        std::optional<size_t> Index(const Outputs& outputs, const std::string& rest) const {
            size_t first = 0;
            size_t count = outputs.types.size();
            size_t colon = 0;
            if (area_.function) {
                colon = rest.rfind(':');
                if (colon == std::string::npos || colon == 0) {
                    return std::nullopt;
                }
                const auto range = outputs.ranges.find(rest.substr(1, colon - 1));
                if (range == outputs.ranges.end()) {
                    return std::nullopt;
                }
                first = static_cast<size_t>(range->second.first);
                count = static_cast<size_t>(range->second.second - range->second.first);
            } else if (rest.empty()) {
                return 0;
            }
            size_t number = 0;
            const char* end = rest.data() + rest.size();
            const auto [stop, error] = std::from_chars(rest.data() + colon + 1, end, number);
            if (error != std::errc() || stop != end || number >= count) {
                return std::nullopt;
            }

            return first + number;
        }

        const Area& area_;
        const std::string function_;
        const tensorflow::FunctionLibraryDefinition& ops_;
        const ::empiric::inner::definition::NodeChecker& node_checker_;
        std::vector<Problem>& problems_;
        std::map<std::string, Outputs> outputs_;
        std::map<std::string, DataType> arguments_;
    };

    std::vector<Problem> Checker::Check(const tensorflow::GraphDef& def) const {
        std::vector<Problem> problems = Find(def);
        if (problems.empty()) {
            problems = FindWhole(def);
        }

        return problems;
    }

    std::vector<Problem> Checker::Find(const tensorflow::GraphDef& def) const {
        tensorflow::GraphDef completed = def;
        completer_.Complete(completed);
        const tensorflow::FunctionLibraryDefinition ops(
            tensorflow::OpRegistry::Global(),
            completed.library()
        );
        std::vector<Problem> problems;
        const Area graph = Area::Of(completed, "");
        Nodes(graph, "", ops, node_checker_, problems).Check();
        for (const tensorflow::FunctionDef& function : def.library().function()) {
            const std::string& name = function.signature().name();
            const Area body = Area::Of(completed, name);
            Nodes(body, name, ops, node_checker_, problems).Check();
        }

        return problems;
    }

    std::vector<Problem> Checker::FindWhole(const tensorflow::GraphDef& def) const {
        tensorflow::GraphDef completed = def;
        completer_.Complete(completed);
        std::vector<Problem> problems;
        for (const tensorflow::FunctionDef& function : def.library().function()) {
            const std::string& name = function.signature().name();
            try {
                function_checker_.Check(completed, name);
            } catch (const ::empiric::inner::tf::Error& error) {
                problems.push_back(
                    {name, "", Without("function " + name + ": graph: ", error.what())}
                );
            }
        }
        if (!problems.empty()) {
            return problems; // the graph may call them: the same again
        }
        try {
            const ::empiric::inner::definition::Checked checked(completed);
        } catch (const ::empiric::inner::tf::Error& error) {
            problems.push_back({"", "", Without("graph: ", error.what())});
        }

        return problems;
    }

    std::string Checker::Without(const std::string& prefix, const std::string& message) {
        return message.starts_with(prefix) ? message.substr(prefix.size()) : message;
    }

}
