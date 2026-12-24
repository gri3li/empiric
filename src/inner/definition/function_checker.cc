#include "inner/definition/function_checker.h"

#include "inner/definition/checked.h"
#include "inner/tf/status.h"

namespace empiric::inner::definition {

    void FunctionChecker::Check(const tensorflow::GraphDef& def, const std::string& name) const {
        const tensorflow::FunctionDef* function = nullptr;
        for (const tensorflow::FunctionDef& f : def.library().function()) {
            if (f.signature().name() == name) {
                function = &f;
            }
        }
        if (!function) {
            return;
        }
        for (const auto& attr : function->signature().attr()) {
            if (!attr.has_default_value()) {
                return; // its call needs a value of it: checked by its calls
            }
        }
        // Only the library: the nodes of the graph are checked apart, and a
        // function is checked where it is called, so this one alone.
        tensorflow::GraphDef scratch;
        *scratch.mutable_library() = def.library();
        *scratch.mutable_versions() = def.versions();
        tensorflow::NodeDef call;
        call.set_name("empiric_check/" + name);
        call.set_op(name);
        for (const auto& arg : function->signature().input_arg()) {
            const tensorflow::DataType type = arg.type();
            if (!arg.type_attr().empty() || !arg.type_list_attr().empty() ||
                !arg.number_attr().empty() || type == tensorflow::DT_RESOURCE ||
                type == tensorflow::DT_VARIANT || type == tensorflow::DT_INVALID) {
                return;
            }
            tensorflow::NodeDef* placeholder = scratch.add_node();
            placeholder->set_name("empiric_check/" + arg.name());
            placeholder->set_op("Placeholder");
            (*placeholder->mutable_attr())["dtype"].set_type(type);
            call.add_input(placeholder->name());
        }
        *scratch.add_node() = std::move(call);
        try {
            const Checked checked(scratch);
        } catch (const tf::Error& error) {
            throw tf::Error("function " + name + ": " + error.what());
        }
    }

}
