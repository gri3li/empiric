#include "cmd/empiric/handlers/fn/inner/details_printer.h"

#include <algorithm>
#include <cstdio>

#include "inner/layout/location.h"

namespace empiric::cmd::empiric::handlers::fn {

    const std::vector<std::string> DetailsPrinter::kParts =
        {"inputs", "outputs", "ret", "callers", "body"};
    const std::vector<std::string> DetailsPrinter::kNodeParts = {"callers", "body"};
    const std::vector<std::string> DetailsPrinter::kFields =
        {"name", "signature", "callers", "file", "description"};
    const std::vector<std::string> DetailsPrinter::kNodeFields = {"name", "op", "file"};

    void DetailsPrinter::Print(const std::string& path) {
        const inner::client::NodeFile located = locator_.LocateFunction(path);
        const tensorflow::GraphDef& def = Graph(located.root);
        const Function f{
            .def = def,
            .function = reader_.Get(def, located.location.function, path),
            .root = located.root,
            .relative = std::filesystem::path(path).is_relative()
        };
        if (!options_.fields.empty()) {
            PrintValues(f);

            return;
        }
        std::string text = first_ ? "" : "\n";
        first_ = false;
        bool blank = false;
        if (options_.parts.empty()) {
            for (const std::string& field : kFields) {
                // Their number is for --field: the part of that name has them all.
                if (field != "callers") {
                    text += Field(field, Value(f, field));
                }
            }
            blank = true;
        }
        for (const std::string& part : kParts) {
            if (!options_.parts.empty() && !options_.parts.contains(part)) {
                continue;
            }
            text += (blank ? "\n" : "") + part + "\n";
            blank = true;
            const std::vector<std::string> lines = Lines(f, part);
            for (const std::string& line : lines) {
                text += "  " + line + "\n";
            }
            if (lines.empty()) {
                text += colorizer_.Colorize(Role::kNone, "-") + "\n";
            }
        }
        std::fputs(text.c_str(), stdout);
    }

    const tensorflow::GraphDef& DetailsPrinter::Graph(const std::filesystem::path& root) {
        const auto it = graphs_.find(root);

        return it != graphs_.end()
            ? it->second
            : graphs_.emplace(root, mount_reader_.ReadGraph(root)).first->second;
    }

    std::string DetailsPrinter::Value(const Function& f, const std::string& field) const {
        const tensorflow::OpDef& signature = f.function.signature();
        if (field == "name") {
            return signature.name();
        }
        if (field == "signature") {
            return formatter_.Signature(signature);
        }
        if (field == "callers") {
            return std::to_string(function_editor_.Callers(f.def, signature.name()).size());
        }
        if (field == "file") {
            return paths_.Format(
                f.root / ::empiric::inner::layout::Location::FunctionPath(signature.name()) /
                    ::empiric::inner::layout::Location::kFunctionFile,
                f.relative
            );
        }
        std::string text = signature.summary();
        if (!signature.description().empty()) {
            text += (text.empty() ? "" : "\n\n") + signature.description();
        }

        return text.empty() ? "-" : text;
    }

    std::vector<DetailsPrinter::Node> DetailsPrinter::Nodes(
        const Function& f,
        const std::string& part
    ) const {
        return part == "callers" ? Callers(f) : Body(f);
    }

    std::vector<DetailsPrinter::Node> DetailsPrinter::Callers(const Function& f) const {
        const std::vector<std::string> callers = function_editor_.Callers(
            f.def,
            f.function.signature().name()
        );
        // Their ops, found in one pass of the graph.
        std::map<std::string, std::string> ops;
        for (const std::string& caller : callers) {
            ops[caller] = "-";
        }
        const auto look = [&ops](const auto& nodes, const std::string& area) {
            for (const tensorflow::NodeDef& node : nodes) {
                const auto it = ops.find(area + node.name());
                if (it != ops.end()) {
                    it->second = node.op();
                }
            }
        };
        look(f.def.node(), "");
        for (const tensorflow::FunctionDef& function : f.def.library().function()) {
            look(function.node_def(), function.signature().name() + ":");
        }
        std::vector<Node> nodes;
        for (const std::string& caller : callers) {
            const std::string file = reader_.CallerFile(f.root, caller, f.relative);
            nodes.push_back(
                {{"name", file.empty() ? caller : caller.substr(caller.find(':') + 1)},
                 {"op", ops.at(caller)},
                 {"file", file.empty() ? "-" : file}}
            );
        }

        return nodes;
    }

    std::vector<DetailsPrinter::Node> DetailsPrinter::Body(const Function& f) const {
        std::vector<Node> nodes;
        for (const tensorflow::NodeDef& node : f.function.node_def()) {
            nodes.push_back(
                {{"name", node.name()},
                 {"op", node.op()},
                 {"file",
                  paths_.Format(
                      f.root /
                          ::empiric::inner::layout::Location::NodePath(
                              f.function.signature().name(),
                              node.name()
                          ),
                      f.relative
                  )}}
            );
        }
        std::sort(nodes.begin(), nodes.end(), [](const Node& a, const Node& b) {
            return a.at("file") < b.at("file");
        });

        return nodes;
    }

    void DetailsPrinter::PrintValues(const Function& f) {
        if (options_.parts.empty()) {
            std::vector<std::string> values;
            values.reserve(options_.fields.size());
            for (const std::string& field : options_.fields) {
                values.push_back(Value(f, field));
            }
            PrintLine(Value(f, "file"), values);

            return;
        }
        for (const std::string& part : kNodeParts) {
            if (!options_.parts.contains(part)) {
                continue;
            }
            for (const Node& node : Nodes(f, part)) {
                std::vector<std::string> values;
                values.reserve(options_.fields.size());
                for (const std::string& field : options_.fields) {
                    values.push_back(node.at(field));
                }
                // The name too: a gradient has no file.
                PrintLine(node.at("file") + "\t" + node.at("name"), values);
            }
        }
    }

    void DetailsPrinter::PrintLine(const std::string& key, const std::vector<std::string>& values) {
        std::string line;
        for (const std::string& value : values) {
            // The first line of a value of many, a description, so it is one line.
            line += (line.empty() ? "" : "\t") + value.substr(0, value.find('\n'));
        }
        if (printed_.insert(key + "\t" + line).second) {
            std::printf("%s\n", line.c_str());
        }
    }

    std::string DetailsPrinter::Field(const std::string& field, const std::string& value) const {
        constexpr size_t kWidth = 13;
        const Role role = value == "-" ? Role::kNone : Role::kValue;
        std::string text = colorizer_.Label(field, kWidth);
        size_t start = 0;
        while (start <= value.size()) {
            const size_t end = std::min(value.find('\n', start), value.size());
            const std::string line = value.substr(start, end - start);
            if (start > 0 && !line.empty()) {
                text += std::string(kWidth, ' ');
            }
            text += (line.empty() ? "" : colorizer_.Colorize(role, line)) + "\n";
            start = end + 1;
        }

        return text;
    }

    std::vector<std::string> DetailsPrinter::Lines(
        const Function& f,
        const std::string& part
    ) const {
        const tensorflow::OpDef& signature = f.function.signature();
        if (part == "inputs") {
            return ArgLines(signature.input_arg());
        }
        if (part == "outputs") {
            return ArgLines(signature.output_arg());
        }
        std::vector<std::pair<std::string, std::string>> pairs;
        if (part == "ret") {
            for (const auto& arg : signature.output_arg()) {
                const auto it = f.function.ret().find(arg.name());
                pairs.emplace_back(arg.name(), it == f.function.ret().end() ? "-" : it->second);
            }

            return Columns(pairs);
        }
        for (const Node& node : Nodes(f, part)) {
            const std::string& file = node.at("file");
            pairs.emplace_back(file == "-" ? node.at("name") : file, node.at("op"));
        }

        return Columns(pairs);
    }

    std::vector<std::string> DetailsPrinter::ArgLines(
        const google::protobuf::RepeatedPtrField<tensorflow::OpDef::ArgDef>& args
    ) const {
        size_t name_width = 0;
        size_t type_width = 0;
        for (const tensorflow::OpDef::ArgDef& arg : args) {
            name_width = std::max(name_width, arg.name().size());
            type_width = std::max(type_width, formatter_.ArgType(arg).size());
        }
        std::vector<std::string> lines;
        for (const tensorflow::OpDef::ArgDef& arg : args) {
            const std::string type = formatter_.ArgType(arg);
            std::string line = colorizer_.Label(arg.name(), name_width + 2) +
                colorizer_.Colorize(Role::kValue, type);
            bool first = true;
            size_t start = 0;
            const std::string& description = arg.description();
            while (!description.empty() && start <= description.size()) {
                const size_t end = std::min(description.find('\n', start), description.size());
                const std::string text = description.substr(start, end - start);
                if (first) {
                    line += std::string(type_width - type.size() + 2, ' ') + text;
                    lines.push_back(line);
                    first = false;
                } else {
                    lines.push_back(std::string(name_width + 2 + type_width + 2, ' ') + text);
                }
                start = end + 1;
            }
            if (first) {
                lines.push_back(line);
            }
        }

        return lines;
    }

    std::vector<std::string> DetailsPrinter::Columns(
        const std::vector<std::pair<std::string, std::string>>& pairs
    ) const {
        size_t width = 0;
        for (const auto& [first, second] : pairs) {
            width = std::max(width, first.size());
        }
        std::vector<std::string> lines;
        lines.reserve(pairs.size());
        for (const auto& [first, second] : pairs) {
            lines.push_back(
                colorizer_.Label(first, width + 2) + colorizer_.Colorize(Role::kValue, second)
            );
        }

        return lines;
    }

}
