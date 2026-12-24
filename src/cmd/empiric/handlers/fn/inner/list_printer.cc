#include "cmd/empiric/handlers/fn/inner/list_printer.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "inner/definition/function_editor.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

    void ListPrinter::Print() const {
        // A name is not needed: any one finds the mount of the current directory.
        const inner::client::NodeFile mount = locator_.LocateFunction("f");
        const tensorflow::GraphDef def = mount_reader_.ReadGraph(mount.root);
        std::vector<const tensorflow::FunctionDef*> functions;
        for (const tensorflow::FunctionDef& function : def.library().function()) {
            functions.push_back(&function);
        }
        std::sort(functions.begin(), functions.end(), [](const auto* a, const auto* b) {
            return a->signature().name() < b->signature().name();
        });
        for (const tensorflow::FunctionDef* function : functions) {
            const std::string& name = function->signature().name();
            std::printf(
                "%s\t%s\t%zu\n",
                name.c_str(),
                formatter_.Signature(function->signature()).c_str(),
                function_editor_.Callers(def, name).size()
            );
        }
    }

}
