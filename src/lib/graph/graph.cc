#include "graph/graph.h"

#include <map>
#include <set>
#include <stdexcept>

#include "google/protobuf/text_format.h"
#include "tensorflow/core/framework/attr_value.pb_text.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tsl/platform/env.h"

namespace tfvfs {

namespace {

bool EndsWith(const std::string& text, const std::string& end) {
    return text.size() >= end.size() &&
           text.compare(text.size() - end.size(), end.size(), end) == 0;
}

std::string Text(const google::protobuf::Message& message) {
    std::string text;
    google::protobuf::TextFormat::PrintToString(message, &text);
    return text;
}

// A map of a proto, which has no order, as pairs sorted by name.
template <typename Map, typename Convert>
Pairs Sorted(const Map& map, Convert convert) {
    Pairs pairs;
    const std::map<std::string, typename Map::mapped_type> sorted(map.begin(), map.end());
    for (const auto& [name, value] : sorted) {
        pairs.emplace_back(name, convert(value));
    }
    return pairs;
}

Node ReadNode(const tensorflow::NodeDef& def, const std::set<std::string>& functions) {
    Node node;
    node.name = def.name();
    node.op = def.op();
    node.attrs = Sorted(def.attr(), [](const tensorflow::AttrValue& value) {
        return tensorflow::ProtoShortDebugString(value);
    });
    node.inputs.assign(def.input().begin(), def.input().end());
    node.definition = Text(def);
    if (functions.count(def.op()) > 0) {
        node.calls.emplace_back("op", def.op());
    }
    for (const auto& [name, value] : node.attrs) {
        const tensorflow::AttrValue& attr = def.attr().at(name);
        if (attr.has_func()) {
            node.calls.emplace_back(name, attr.func().name());
        }
        for (int i = 0; i < attr.list().func_size(); ++i) {
            node.calls.emplace_back(name + "." + std::to_string(i), attr.list().func(i).name());
        }
    }
    return node;
}

Function ReadFunction(
    const tensorflow::FunctionDef& def, const std::set<std::string>& functions
) {
    Function function;
    function.name = def.signature().name();
    function.signature = Text(def.signature());
    function.attrs = Sorted(def.attr(), [](const tensorflow::AttrValue& value) {
        return tensorflow::ProtoShortDebugString(value);
    });
    for (const tensorflow::OpDef::ArgDef& arg : def.signature().input_arg()) {
        function.args.emplace_back(arg.name(), Text(arg));
    }
    function.results = Sorted(def.ret(), [](const std::string& source) { return source; });
    for (const tensorflow::NodeDef& node : def.node_def()) {
        function.nodes.push_back(ReadNode(node, functions));
    }
    function.definition = Text(def);
    return function;
}

} // namespace

Graph LoadGraph(const std::string& path) {
    tensorflow::GraphDef def;
    tsl::Env* env = tsl::Env::Default();
    const absl::Status status = EndsWith(path, ".pbtxt")
                                    ? tsl::ReadTextProto(env, path, &def)
                                    : tsl::ReadBinaryProto(env, path, &def);
    if (!status.ok()) {
        throw std::runtime_error(std::string(status.message()));
    }
    // A node calls a function by its name, so the names come first.
    std::set<std::string> names;
    for (const tensorflow::FunctionDef& function : def.library().function()) {
        names.insert(function.signature().name());
    }
    Graph graph;
    for (const tensorflow::NodeDef& node : def.node()) {
        graph.nodes.push_back(ReadNode(node, names));
    }
    for (const tensorflow::FunctionDef& function : def.library().function()) {
        graph.functions.push_back(ReadFunction(function, names));
    }
    return graph;
}

std::string InputNode(const std::string& input) {
    const size_t begin = !input.empty() && input[0] == '^' ? 1 : 0;
    const size_t colon = input.find(':', begin);
    return input.substr(begin, colon == std::string::npos ? colon : colon - begin);
}

bool IsArgument(const std::string& input) {
    return !input.empty() && input[0] != '^' && input.find(':') == std::string::npos;
}

} // namespace tfvfs
