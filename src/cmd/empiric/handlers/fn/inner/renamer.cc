#include "cmd/empiric/handlers/fn/inner/renamer.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <stdexcept>

#include "client/client.h"
#include "definition/check.h"
#include "definition/edit.h"
#include "layout/layout.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

void Renamer::Rename(const std::string& name, const std::string& to) const {
    const client::NodeFile located = client::LocateFunction(name);
    const std::string& function = located.location.function;
    const tensorflow::GraphDef def = client::ReadGraph(located.root);
    reader_.Get(def, function, name);
    if (definition::IsOp(to)) {
        throw std::runtime_error(to + ": an op of TensorFlow, which no function is named as");
    }
    editor_.Checked(def, to, [&](tensorflow::GraphDef& next) {
        definition::RenameFunction(next, function, to);
    });
    const std::string a = (located.root / layout::FunctionPath(function)).string();
    const std::string b = (located.root / layout::FunctionPath(to)).string();
    if (std::rename(a.c_str(), b.c_str()) != 0) {
        throw std::runtime_error(
            name + ": " + std::strerror(errno) +
            "; the graph changed after the check, see the log of empiricd (empiric mount show)"
        );
    }
}

} // namespace empiric::cmd::empiric::handlers::fn
