#include "cmd/empiric/handlers/op/inner/list_printer.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiric::handlers::op {

    void ListPrinter::Print(const Options& options) const {
        const tensorflow::OpList list = registry_.All();
        std::vector<const tensorflow::OpDef*> ops;
        for (const tensorflow::OpDef& op : list.op()) {
            if ((options.internal || !op.name().starts_with('_')) &&
                (!options.kernel_only || registry_.RunsOnCpu(op.name()))) {
                ops.push_back(&op);
            }
        }
        std::sort(ops.begin(), ops.end(), [](const auto* a, const auto* b) {
            return a->name() < b->name();
        });
        for (const tensorflow::OpDef* op : ops) {
            std::string summary = op->summary();
            std::replace(summary.begin(), summary.end(), '\n', ' '); // on one line
            std::printf(
                "%s%s%s\n",
                op->name().c_str(),
                summary.empty() ? "" : "\t",
                summary.c_str()
            );
        }
    }

}
