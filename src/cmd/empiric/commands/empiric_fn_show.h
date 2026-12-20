// empiric fn show <function>: one function of the graph, as op show tells an
// op: its signature, its file, then its parts: the ret, what calls it, and
// its body, the files of its nodes with their ops.
//
//   SquareOf(x: float) -> y: float
//
//   file  library/SquareOf/function.pbtxt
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
#include "definition/edit.h"
#include "empiric_fn.h"
#include "empiric_op_show.h"
#include "layout/layout.h"
#include "style/style.h"

namespace empiric {

// What only empiric fn show uses.
namespace fn_show {

// A part: a heading, then its lines, each after two spaces; - for none.
inline std::string Part(const std::string& heading, const std::vector<std::string>& lines) {
    std::string text = "\n" + heading + "\n";
    for (const std::string& line : lines) {
        text += "  " + line + "\n";
    }
    if (lines.empty()) {
        text += op_show::Paint(style::Role::kNone, "-") + "\n";
    }
    return text;
}

// Pairs as lines of two columns, the first as wide as the longest.
inline std::vector<std::string>
Columns(const std::vector<std::pair<std::string, std::string>>& pairs) {
    size_t width = 0;
    for (const auto& [first, second] : pairs) {
        width = std::max(width, first.size());
    }
    std::vector<std::string> lines;
    for (const auto& [first, second] : pairs) {
        lines.push_back(
            style::Label(first, width + 2) + op_show::Paint(style::Role::kValue, second)
        );
    }
    return lines;
}

} // namespace fn_show

inline CLI::App* EmpiricFnShow(CLI::App& group) {
    CLI::App* command = group.add_subcommand(
        "show",
        "Print a function: its signature, ret, what calls it and the files of its body"
    );
    auto name = std::make_shared<std::string>();
    command->add_option("function", *name, "The function, such as SquareOf or library/SquareOf")
        ->type_name("<function>")
        ->required();
    command->callback([name] {
        const client::NodeFile located = client::LocateFunction(*name);
        const std::string& function = located.location.function;
        const bool relative = std::filesystem::path(*name).is_relative();
        const tensorflow::GraphDef def = client::ReadGraph(located.root);
        const tensorflow::FunctionDef& f = fn::Get(def, function, *name);
        const tensorflow::OpDef& signature = f.signature();
        std::string text = op_show::Paint(style::Role::kTitle, function) +
            op_show::Paint(style::Role::kNone, "(") + op_show::Args(signature.input_arg()) +
            op_show::Paint(style::Role::kNone, ")") + " " +
            op_show::Paint(style::Role::kNone, "->") + " " + op_show::Args(signature.output_arg()) +
            "\n";
        const std::string file = client::Display(
            located.root / layout::FunctionPath(function) / layout::kFunctionFile,
            relative
        );
        text += "\n" + style::Label("file", 6) + op_show::Paint(style::Role::kValue, file) + "\n";
        std::vector<std::pair<std::string, std::string>> ret;
        for (const auto& arg : signature.output_arg()) {
            const auto it = f.ret().find(arg.name());
            ret.emplace_back(arg.name(), it == f.ret().end() ? "-" : it->second);
        }
        text += fn_show::Part("ret", fn_show::Columns(ret));
        std::vector<std::string> calls;
        for (const std::string& caller : definition::Callers(def, function)) {
            const std::string path = fn::CallerFile(located.root, caller, relative);
            calls.push_back(path.empty() ? caller : path);
        }
        text += fn_show::Part("calls", calls);
        std::vector<std::pair<std::string, std::string>> body;
        for (const tensorflow::NodeDef& node : f.node_def()) {
            body.emplace_back(
                client::Display(located.root / layout::NodePath(function, node.name()), relative),
                node.op()
            );
        }
        std::sort(body.begin(), body.end());
        text += fn_show::Part("body", fn_show::Columns(body));
        std::fputs(text.c_str(), stdout);
    });
    return command;
}

} // namespace empiric
