// empiric fn show <function>: one function of the graph, as op show tells an
// op: its signature, its summary and description when it has them, its file,
// then its parts: its inputs and outputs, each with its type and description,
// the ret, what calls it, and its body, the files of its nodes with their ops.
//
//   SquareOf(x: float) -> y: float
//
//     The square of a number.
//
//   file  library/SquareOf/function.pbtxt
//
//   inputs
//     x  float  A number.
//
//   outputs
//     y  float  Its square.
//
//   ret
//     y  mul:z:0
//
//   calls
//     nodes/y.pbtxt
//
//   body
//     library/SquareOf/nodes/mul.pbtxt  Mul

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "client/client.h"
#include "cmd/empiric/components/function_reader.h"
#include "cmd/empiric/components/op_signature_formatter.h"
#include "components/text_colorizer.h"
#include "definition/edit.h"
#include "empiric_fn.h"
#include "layout/layout.h"
#include "style/style.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric {

// What only empiric fn show uses.
namespace fn_show {

// A part: a heading, then its lines, each after two spaces; - for none.
inline std::string Part(
    const TextColorizer& colorizer,
    const std::string& heading,
    const std::vector<std::string>& lines
) {
    std::string text = "\n" + heading + "\n";
    for (const std::string& line : lines) {
        text += "  " + line + "\n";
    }
    if (lines.empty()) {
        text += colorizer.Colorize(TextColorizer::Role::kNone, "-") + "\n";
    }
    return text;
}

// The arguments as lines: the name, its type painted, then its description,
// if it has one, the lines of a long one under its first.
inline std::vector<std::string> ArgLines(
    const TextColorizer& colorizer,
    const OpSignatureFormatter& formatter,
    const google::protobuf::RepeatedPtrField<tensorflow::OpDef::ArgDef>& args
) {
    size_t name_width = 0;
    size_t type_width = 0;
    for (const tensorflow::OpDef::ArgDef& arg : args) {
        name_width = std::max(name_width, arg.name().size());
        type_width = std::max(type_width, formatter.ArgType(arg).size());
    }
    std::vector<std::string> lines;
    for (const tensorflow::OpDef::ArgDef& arg : args) {
        const std::string type = formatter.ArgType(arg);
        std::string line = colorizer.Label(arg.name(), name_width + 2) +
            colorizer.Colorize(TextColorizer::Role::kValue, type);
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

// Pairs as lines of two columns, the first as wide as the longest.
inline std::vector<std::string> Columns(
    const TextColorizer& colorizer,
    const std::vector<std::pair<std::string, std::string>>& pairs
) {
    size_t width = 0;
    for (const auto& [first, second] : pairs) {
        width = std::max(width, first.size());
    }
    std::vector<std::string> lines;
    for (const auto& [first, second] : pairs) {
        lines.push_back(
            colorizer.Label(first, width + 2) +
            colorizer.Colorize(TextColorizer::Role::kValue, second)
        );
    }
    return lines;
}

} // namespace fn_show

inline CLI::App* EmpiricFnShow(CLI::App& group) {
    CLI::App* command = group.add_subcommand(
        "show",
        "Print a function: its signature, description, arguments, ret, what calls it and the "
        "files of its body"
    );
    auto name = std::make_shared<std::string>();
    command->add_option("function", *name, "The function, such as SquareOf or library/SquareOf")
        ->type_name("<function>")
        ->required();
    command->callback([name] {
        const FunctionReader reader;

        const TextColorizer colorizer(style::On(style::Stream::kOut));
        const OpSignatureFormatter formatter(colorizer);

        const client::NodeFile located = client::LocateFunction(*name);
        const std::string& function = located.location.function;
        const bool relative = std::filesystem::path(*name).is_relative();
        const tensorflow::GraphDef def = client::ReadGraph(located.root);
        const tensorflow::FunctionDef& f = reader.Get(def, function, *name);
        const tensorflow::OpDef& signature = f.signature();
        // Its signature and contract, as op show tells those of an op.
        std::string text = formatter.Head(function, signature);
        const std::string file = client::Display(
            located.root / layout::FunctionPath(function) / layout::kFunctionFile,
            relative
        );
        text += "\n" + colorizer.Label("file", 6) +
            colorizer.Colorize(TextColorizer::Role::kValue, file) + "\n";
        text += fn_show::Part(
            colorizer,
            "inputs",
            fn_show::ArgLines(colorizer, formatter, signature.input_arg())
        );
        text += fn_show::Part(
            colorizer,
            "outputs",
            fn_show::ArgLines(colorizer, formatter, signature.output_arg())
        );
        std::vector<std::pair<std::string, std::string>> ret;
        for (const auto& arg : signature.output_arg()) {
            const auto it = f.ret().find(arg.name());
            ret.emplace_back(arg.name(), it == f.ret().end() ? "-" : it->second);
        }
        text += fn_show::Part(colorizer, "ret", fn_show::Columns(colorizer, ret));
        std::vector<std::string> calls;
        for (const std::string& caller : definition::Callers(def, function)) {
            const std::string path = reader.CallerFile(located.root, caller, relative);
            calls.push_back(path.empty() ? caller : path);
        }
        text += fn_show::Part(colorizer, "calls", calls);
        std::vector<std::pair<std::string, std::string>> body;
        for (const tensorflow::NodeDef& node : f.node_def()) {
            body.emplace_back(
                client::Display(located.root / layout::NodePath(function, node.name()), relative),
                node.op()
            );
        }
        std::sort(body.begin(), body.end());
        text += fn_show::Part(colorizer, "body", fn_show::Columns(colorizer, body));
        std::fputs(text.c_str(), stdout);
    });
    return command;
}

} // namespace empiric
