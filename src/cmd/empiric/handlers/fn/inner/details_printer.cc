#include "cmd/empiric/handlers/fn/inner/details_printer.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>

#include "inner/definition/function_editor.h"
#include "inner/layout/location.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

    void DetailsPrinter::Print(const std::string& name) const {
        const inner::client::NodeFile located = locator_.LocateFunction(name);
        const std::string& function = located.location.function;
        const bool relative = std::filesystem::path(name).is_relative();
        const tensorflow::GraphDef def = mount_reader_.ReadGraph(located.root);
        const tensorflow::FunctionDef& f = reader_.Get(def, function, name);
        const tensorflow::OpDef& signature = f.signature();
        // Its signature and contract, as op show tells those of an op.
        std::string text = formatter_.Head(function, signature);
        const std::string file = paths_.Format(
            located.root / ::empiric::inner::layout::Location::FunctionPath(function) /
                ::empiric::inner::layout::Location::kFunctionFile,
            relative
        );
        text += "\n" + colorizer_.Label("file", 6) +
            colorizer_.Colorize(::empiric::inner::text::Colorizer::Role::kValue, file) + "\n";
        text += Part("inputs", ArgLines(signature.input_arg()));
        text += Part("outputs", ArgLines(signature.output_arg()));
        std::vector<std::pair<std::string, std::string>> ret;
        for (const auto& arg : signature.output_arg()) {
            const auto it = f.ret().find(arg.name());
            ret.emplace_back(arg.name(), it == f.ret().end() ? "-" : it->second);
        }
        text += Part("ret", Columns(ret));
        std::vector<std::string> calls;
        for (const std::string& caller : function_editor_.Callers(def, function)) {
            const std::string path = reader_.CallerFile(located.root, caller, relative);
            calls.push_back(path.empty() ? caller : path);
        }
        text += Part("calls", calls);
        std::vector<std::pair<std::string, std::string>> body;
        for (const tensorflow::NodeDef& node : f.node_def()) {
            body.emplace_back(
                paths_.Format(
                    located.root /
                        ::empiric::inner::layout::Location::NodePath(function, node.name()),
                    relative
                ),
                node.op()
            );
        }
        std::sort(body.begin(), body.end());
        text += Part("body", Columns(body));
        std::fputs(text.c_str(), stdout);
    }

    std::string DetailsPrinter::Part(
        const std::string& heading,
        const std::vector<std::string>& lines
    ) const {
        std::string text = "\n" + heading + "\n";
        for (const std::string& line : lines) {
            text += "  " + line + "\n";
        }
        if (lines.empty()) {
            text += colorizer_.Colorize(::empiric::inner::text::Colorizer::Role::kNone, "-") + "\n";
        }

        return text;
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
                colorizer_.Colorize(::empiric::inner::text::Colorizer::Role::kValue, type);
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
                colorizer_.Label(first, width + 2) +
                colorizer_.Colorize(::empiric::inner::text::Colorizer::Role::kValue, second)
            );
        }

        return lines;
    }

}
