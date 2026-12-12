#include "graph/graph.h"

#include <map>
#include <stdexcept>

#include "google/protobuf/text_format.h"
#include "tensorflow/core/framework/attr_value.pb_text.h"
#include "tsl/platform/env.h"

namespace tfvfs {

namespace {

bool EndsWith(const std::string& text, const std::string& end) {
    return text.size() >= end.size() &&
           text.compare(text.size() - end.size(), end.size(), end) == 0;
}

} // namespace

tensorflow::GraphDef LoadGraph(const std::string& path) {
    tensorflow::GraphDef def;
    tsl::Env* env = tsl::Env::Default();
    const absl::Status status = EndsWith(path, ".pbtxt")
                                    ? tsl::ReadTextProto(env, path, &def)
                                    : tsl::ReadBinaryProto(env, path, &def);
    if (!status.ok()) {
        throw std::runtime_error(std::string(status.message()));
    }
    return def;
}

std::string Text(const google::protobuf::Message& message) {
    std::string text;
    google::protobuf::TextFormat::PrintToString(message, &text);
    return text;
}

std::string AttrText(const tensorflow::AttrValue& value) {
    return tensorflow::ProtoShortDebugString(value);
}

std::string InputNode(const std::string& input) {
    const size_t begin = !input.empty() && input[0] == '^' ? 1 : 0;
    const size_t colon = input.find(':', begin);
    return input.substr(begin, colon == std::string::npos ? colon : colon - begin);
}

bool IsArgument(const std::string& input) {
    return !input.empty() && input[0] != '^' && input.find(':') == std::string::npos;
}

Pairs Calls(const tensorflow::NodeDef& node, bool op_is_function) {
    Pairs calls;
    if (op_is_function) {
        calls.emplace_back("op", node.op());
    }
    // The attributes of a proto have no order. Pointers: a value may hold a
    // big tensor.
    std::map<std::string, const tensorflow::AttrValue*> attrs;
    for (const auto& [name, attr] : node.attr()) {
        attrs[name] = &attr;
    }
    for (const auto& [name, attr] : attrs) {
        if (attr->has_func()) {
            calls.emplace_back(name, attr->func().name());
        }
        for (int i = 0; i < attr->list().func_size(); ++i) {
            calls.emplace_back(name + "." + std::to_string(i), attr->list().func(i).name());
        }
    }
    return calls;
}

} // namespace tfvfs
