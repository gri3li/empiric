// empiric reference ops [-a] [-k]: the ops of TensorFlow, one per line, by
// name, as `name<TAB>summary`, the summary when TensorFlow has one. Made for
// pipes, so it has no filter of its own:
//
//   empiric ref ops | grep -i matmul
//   empiric ref ops | cut -f1
//
// The internal ops, _Send and the like, are left out unless --all.
// --kernel keeps the ops that a server of empiricd runs: those with a kernel
// for CPU.

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "attr/attr.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric {

// What empiric reference ops and op share.
namespace reference {

// A text on one line: its line breaks as spaces.
inline std::string OneLine(std::string text) {
    std::replace(text.begin(), text.end(), '\n', ' ');
    return text;
}

// Whether a server of empiricd runs `op`: it has a kernel for CPU.
inline bool Runs(const std::string& op) {
    const std::vector<std::string> devices = attr::Devices(op);
    return std::find(devices.begin(), devices.end(), "CPU") != devices.end();
}

} // namespace reference

inline CLI::App* EmpiricReferenceOps(CLI::App& reference) {
    CLI::App* command = reference.add_subcommand(
        "ops",
        "the ops of TensorFlow, one per line, by name: name<TAB>summary;\n"
        "for grep, cut -f1, fzf"
    );
    // The values live as long as the command: its callback holds them.
    auto all = std::make_shared<bool>(false);
    auto kernel = std::make_shared<bool>(false);
    command->add_flag("-a,--all", *all, "the internal ops too, those of _, such as _Send");
    command->add_flag(
        "-k,--kernel",
        *kernel,
        "only the ops a server of empiricd runs: those with a kernel for CPU"
    );
    command->callback([all, kernel] {
        const tensorflow::OpList list = attr::AllOps();
        std::vector<const tensorflow::OpDef*> ops;
        for (const tensorflow::OpDef& op : list.op()) {
            if ((*all || !op.name().starts_with('_')) && (!*kernel || reference::Runs(op.name()))) {
                ops.push_back(&op);
            }
        }
        std::sort(ops.begin(), ops.end(), [](const auto* a, const auto* b) {
            return a->name() < b->name();
        });
        for (const tensorflow::OpDef* op : ops) {
            const std::string summary = reference::OneLine(op->summary());
            std::printf(
                "%s%s%s\n",
                op->name().c_str(),
                summary.empty() ? "" : "\t",
                summary.c_str()
            );
        }
    });
    return command;
}

} // namespace empiric
