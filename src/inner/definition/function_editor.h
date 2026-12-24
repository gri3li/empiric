// The changes of the functions of the library, as wholes. Each change changes
// `def` or throws EditError and leaves `def` as it was. A function is called by
// a node whose op is its name, or that names it in an attribute of a function,
// such as `body` of While; and by a gradient of the library.

#pragma once

#include <string>
#include <vector>

#include "inner/definition/validator.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::inner::definition {

    class FunctionEditor {
      public:
        // `validator` must outlive the editor.
        explicit FunctionEditor(const Validator& validator)
            : validator_(validator) {}

        // Adds a function `name` with no arguments, outputs or body.
        void Make(tensorflow::GraphDef& def, const std::string& name) const;

        // Puts `function` in place of the function of its name, but its body: all
        // else of it, such as its signature and ret, comes from `function`, which
        // has no body of its own (kInvalid). Its ret names nodes of the body or
        // arguments.
        void Put(tensorflow::GraphDef& def, const tensorflow::FunctionDef& function) const;

        // Removes a function that nothing calls (kInUse) and whose body is empty
        // (kNotEmpty).
        void Remove(tensorflow::GraphDef& def, const std::string& name) const;

        // Renames a function, and what calls it follows.
        void Rename(
            tensorflow::GraphDef& def,
            const std::string& from,
            const std::string& to
        ) const;

        // What calls the function `name`: "y" for a node of the graph, "f:mul" for
        // a node of the body of f, "gradient of f" for the library.
        std::vector<std::string> Callers(
            const tensorflow::GraphDef& def,
            const std::string& name
        ) const;

      private:
        // Whether `node` calls the function `name`.
        static bool Calls(const tensorflow::NodeDef& node, const std::string& name);

        static void RenameFunctions(
            tensorflow::AttrValue& value,
            const std::string& from,
            const std::string& to
        );

        static void RenameCalls(
            tensorflow::NodeDef& node,
            const std::string& from,
            const std::string& to
        );

        const Validator& validator_;
    };

}
