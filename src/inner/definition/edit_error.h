// Why a change of a graph was refused (NodeEditor, FunctionEditor,
// Validator).

#pragma once

#include <stdexcept>
#include <string>

namespace empiric::inner::definition {

    // Why a change was refused.
    enum class Fault {
        kNotFound, // no such node or scope
        kExists, // the new name is taken
        kInvalid, // a bad name, or a node that is wrong in itself
        kNotEmpty, // a function whose body has nodes
    };

    struct EditError : std::runtime_error {
        EditError(Fault fault, const std::string& message)
            : std::runtime_error(message)
            , fault(fault) {}

        Fault fault;
    };

}
