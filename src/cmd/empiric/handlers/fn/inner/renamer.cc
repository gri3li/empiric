#include "cmd/empiric/handlers/fn/inner/renamer.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <stdexcept>

#include "inner/definition/edit_error.h"
#include "inner/definition/function_editor.h"
#include "inner/layout/location.h"
#include "inner/op/registry.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

    void Renamer::Rename(const std::string& name, const std::string& to) const {
        const inner::client::NodeFile located = locator_.LocateFunction(name);
        const std::string& function = located.location.function;
        const tensorflow::GraphDef def = mount_reader_.ReadGraph(located.root);
        reader_.Get(def, function, name);
        if (registry_.Has(to)) {
            throw std::runtime_error(to + ": an op of TensorFlow, which no function is named as");
        }
        // A new name that all its callers follow breaks nothing.
        tensorflow::GraphDef next = def;
        try {
            function_editor_.Rename(next, function, to);
        } catch (const ::empiric::inner::definition::EditError& error) {
            throw std::runtime_error(error.what());
        }
        const std::string a =
            (located.root / ::empiric::inner::layout::Location::FunctionPath(function)).string();
        const std::string b =
            (located.root / ::empiric::inner::layout::Location::FunctionPath(to)).string();
        if (std::rename(a.c_str(), b.c_str()) != 0) {
            throw std::runtime_error(
                name + ": " + std::strerror(errno) +
                "; the graph changed after the check, see the log of empiricd (empiric mount show)"
            );
        }
    }

}
