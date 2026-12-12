#include "tree.h"

#include <map>
#include <set>
#include <utility>

#include "google/protobuf/text_format.h"
#include "tensorflow/core/framework/attr_value.pb_text.h"

namespace tfvfs {

namespace {

using Parts = std::vector<std::string>;

Parts Split(const std::string& path) {
    Parts parts;
    size_t begin = 0;
    while (begin < path.size()) {
        size_t end = path.find('/', begin);
        if (end == std::string::npos) {
            end = path.size();
        }
        if (end > begin) {
            parts.push_back(path.substr(begin, end - begin));
        }
        begin = end + 1;
    }
    return parts;
}

// parts[begin], ..., parts[end - 1], with slashes between.
std::string Join(const Parts& parts, size_t begin, size_t end) {
    std::string text;
    for (size_t i = begin; i < end; ++i) {
        text += (i > begin ? "/" : "") + parts[i];
    }
    return text;
}

bool StartsWith(const std::string& text, const std::string& start) {
    return text.compare(0, start.size(), start) == 0;
}

Entry Dir(std::vector<std::string> names = {}) {
    return {S_IFDIR | 0555, "", std::move(names)};
}

Entry File(std::string text) {
    return {S_IFREG | 0444, std::move(text), {}};
}

Entry Link(std::string target) {
    return {S_IFLNK | 0777, std::move(target), {}};
}

// A message as in a .pbtxt.
std::string Text(const google::protobuf::Message& message) {
    std::string text;
    google::protobuf::TextFormat::PrintToString(message, &text);
    return text;
}

// An attribute value in short, such as "type: DT_FLOAT", and a new line.
std::string AttrText(const tensorflow::AttrValue& value) {
    return tensorflow::ProtoShortDebugString(value) + "\n";
}

// The node or argument of an input: "x" for "x", "x:1", "^x", and "mul" for
// "mul:z:0" in the body of a function.
std::string InputNode(const std::string& input) {
    const size_t begin = !input.empty() && input[0] == '^' ? 1 : 0;
    const size_t colon = input.find(':', begin);
    return input.substr(begin, colon == std::string::npos ? colon : colon - begin);
}

// Whether an input in the body of a function is an argument: "x", not
// "mul:z:0" or "^x".
bool IsArgument(const std::string& input) {
    return !input.empty() && input[0] != '^' && input.find(':') == std::string::npos;
}

// The functions a node calls, by what calls them: "op" when its operation is a
// function of the library, then the attributes, such as "f" or "then_branch"
// ("branches.0" in a list), sorted by name.
std::vector<std::pair<std::string, std::string>> Calls(
    const State& state, const tensorflow::NodeDef& node
) {
    std::vector<std::pair<std::string, std::string>> calls;
    if (state.functions.count(node.op()) > 0) {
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

// The names of a map of a proto, which has no order, sorted.
template <typename Map>
std::vector<std::string> SortedNames(const Map& map) {
    std::set<std::string> names;
    for (const auto& [name, value] : map) {
        names.insert(name);
    }
    return {names.begin(), names.end()};
}

// The nodes of the graph, in nodes/, or of a function, in functions/f/nodes/.
struct Area {
    const State& state;
    const NodeIndex& nodes;
    std::string root;  // leads from the directory of the area to the root
    bool in_function;  // an input may be an argument
};

// Whether `name` is a scope: some node is in it, such as "dense/MatMul" in
// "dense".
bool IsScope(const NodeIndex& nodes, const std::string& name) {
    const auto it = nodes.lower_bound(name + "/");
    return it != nodes.end() && StartsWith(it->first, name + "/");
}

// The names right in the scope `scope`; "" is the area itself.
void AddScopeNames(const NodeIndex& nodes, const std::string& scope, std::set<std::string>& names) {
    const std::string prefix = scope.empty() ? "" : scope + "/";
    for (auto it = nodes.lower_bound(prefix);
         it != nodes.end() && StartsWith(it->first, prefix);
         ++it) {
        const std::string rest = it->first.substr(prefix.size());
        names.insert(rest.substr(0, rest.find('/')));
    }
}

// The number of an input: "0", "1", ...; none for "01" or "x".
std::optional<size_t> InputNumber(const std::string& text) {
    if (text.empty() || text.size() > 9 || text.find_first_not_of("0123456789") != std::string::npos ||
        (text.size() > 1 && text[0] == '0')) {
        return std::nullopt;
    }
    return std::stoul(text);
}

// A file or directory in the directory of `node`: `rest` is its path there,
// such as {"attrs", "T"}.
std::optional<Entry> InNode(
    const Area& area, const tensorflow::NodeDef& node, const Parts& rest, bool list
) {
    const std::string& what = rest[0];
    // `up` leads from a directory of the node, such as inputs/, back to the
    // directory of the area: "../" more for each scope.
    std::string up = "../../";
    for (char c : node.name()) {
        if (c == '/') {
            up += "../";
        }
    }
    const auto calls = Calls(area.state, node);
    if (rest.size() == 1) {
        if (what == "def") {
            return File(Text(node));
        }
        if (what == "op") {
            return File(node.op() + "\n");
        }
        if (what == "attrs") {
            return Dir(list ? SortedNames(node.attr()) : std::vector<std::string>{});
        }
        if (what == "inputs") {
            std::vector<std::string> names;
            for (int i = 0; list && i < node.input_size(); ++i) {
                names.push_back(std::to_string(i));
            }
            return Dir(names);
        }
        if (what == "calls" && !calls.empty()) {
            std::vector<std::string> names;
            for (const auto& [by, function] : calls) {
                names.push_back(by);
            }
            return Dir(names);
        }
        return std::nullopt;
    }
    if (rest.size() != 2) {
        return std::nullopt;
    }
    const std::string& name = rest[1];
    if (what == "attrs") {
        const auto it = node.attr().find(name);
        if (it != node.attr().end()) {
            return File(AttrText(it->second));
        }
    }
    // By the number of the input: a node may be an input twice. The link goes
    // to the node or the argument; the number of the output is in `def` only.
    if (what == "inputs") {
        const std::optional<size_t> i = InputNumber(name);
        if (i && *i < static_cast<size_t>(node.input_size())) {
            const std::string& input = node.input(static_cast<int>(*i));
            return Link(area.in_function && IsArgument(input) ? up + "../args/" + input
                                                              : up + InputNode(input));
        }
    }
    if (what == "calls") {
        for (const auto& [by, function] : calls) {
            if (by == name) {
                return Link(up + area.root + "functions/" + function);
            }
        }
    }
    return std::nullopt;
}

// An entry in the area: parts[from], ... is its path there.
std::optional<Entry> InArea(const Area& area, const Parts& parts, size_t from, bool list) {
    // A node or a scope is a directory; a node may be a scope too.
    const std::string name = Join(parts, from, parts.size());
    const auto node = area.nodes.find(name);
    const bool is_node = from < parts.size() && node != area.nodes.end();
    const bool is_scope = from == parts.size() || IsScope(area.nodes, name);
    if (is_node || is_scope) {
        std::set<std::string> names;
        if (list && is_node) {
            names = {"attrs", "def", "inputs", "op"};
            if (!Calls(area.state, *node->second).empty()) {
                names.insert("calls");
            }
        }
        if (list && is_scope) {
            AddScopeNames(area.nodes, name, names);
        }
        return Dir({names.begin(), names.end()});
    }
    // Else a file in a node: the longest name of a node first.
    for (size_t end = parts.size() - 1; end > from; --end) {
        const auto it = area.nodes.find(Join(parts, from, end));
        if (it != area.nodes.end()) {
            return InNode(area, *it->second, Parts(parts.begin() + end, parts.end()), list);
        }
    }
    return std::nullopt;
}

// An entry in functions/<name>/: parts[2], ... is its path there.
std::optional<Entry> InFunction(
    const State& state, const FunctionIndex& function, const Parts& parts, bool list
) {
    const tensorflow::FunctionDef& def = *function.def;
    if (parts.size() == 2) {
        return Dir({"args", "attrs", "def", "nodes", "results", "signature"});
    }
    const std::string& what = parts[2];
    if (what == "nodes") {
        return InArea({state, function.nodes, "../../../", true}, parts, 3, list);
    }
    if (parts.size() == 3) {
        if (what == "def") {
            return File(Text(def));
        }
        if (what == "signature") {
            return File(Text(def.signature()));
        }
        if (what == "attrs") {
            return Dir(list ? SortedNames(def.attr()) : std::vector<std::string>{});
        }
        if (what == "args") {
            std::set<std::string> names;
            for (const tensorflow::OpDef::ArgDef& arg : def.signature().input_arg()) {
                names.insert(arg.name());
            }
            return Dir(list ? std::vector<std::string>(names.begin(), names.end())
                            : std::vector<std::string>{});
        }
        if (what == "results") {
            return Dir(list ? SortedNames(def.ret()) : std::vector<std::string>{});
        }
        return std::nullopt;
    }
    if (parts.size() != 4) {
        return std::nullopt;
    }
    const std::string& name = parts[3];
    if (what == "attrs") {
        const auto it = def.attr().find(name);
        if (it != def.attr().end()) {
            return File(AttrText(it->second));
        }
    }
    if (what == "args") {
        for (const tensorflow::OpDef::ArgDef& arg : def.signature().input_arg()) {
            if (arg.name() == name) {
                return File(Text(arg));
            }
        }
    }
    if (what == "results") {
        const auto it = def.ret().find(name);
        if (it != def.ret().end()) {
            const std::string& source = it->second;
            return Link(IsArgument(source) ? "../args/" + source : "../nodes/" + InputNode(source));
        }
    }
    return std::nullopt;
}

} // namespace

std::optional<Entry> Resolve(const State& state, const std::string& path, bool list) {
    const Parts parts = Split(path);
    if (parts.empty()) {
        return Dir({"functions", "nodes"});
    }
    if (parts[0] == "nodes") {
        return InArea({state, state.nodes, "../", false}, parts, 1, list);
    }
    if (parts[0] != "functions") {
        return std::nullopt;
    }
    if (parts.size() == 1) {
        std::vector<std::string> names;
        for (const auto& [name, function] : state.functions) {
            names.push_back(name);
        }
        return Dir(names);
    }
    const auto function = state.functions.find(parts[1]);
    if (function == state.functions.end()) {
        return std::nullopt;
    }
    return InFunction(state, function->second, parts, list);
}

} // namespace tfvfs
