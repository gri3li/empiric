// The nodes a change is in: those of the graph, or of the body of a function,
// where an input is as TensorFlow has it there: `x`, an argument of the
// function, `mul:z:0`, an output of a node by its name, or `^mul`; and the
// `ret` and `control_ret` of the function name its nodes too, as inputs do.

#pragma once

#include <functional>
#include <set>
#include <string>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::inner::definition {

    struct Area {
        // A new name, or "" to keep it.
        using Renaming = std::function<std::string(const std::string&)>;

        // How a colocation, a value of _class, names a node: loc:@x.
        static constexpr const char* kColocation = "loc:@";

        // The area of `function` of `def`, "" for the graph. Throws EditError,
        // kNotFound, if there is no such function.
        static Area Of(tensorflow::GraphDef& def, const std::string& function);

        // The function `name` of the library of `def`; none if it has not.
        static tensorflow::FunctionDef* FindFunction(
            tensorflow::GraphDef& def,
            const std::string& name
        );

        static std::set<std::string> Names(
            const google::protobuf::RepeatedPtrField<tensorflow::NodeDef>& nodes
        );

        // The index of the node `name`, -1 for none.
        int Find(const std::string& name) const;

        // Whether an input is an argument of the body, not a node.
        bool IsArgument(const std::string& input) const;

        // The nodes a node names: its inputs and its colocations.
        std::set<std::string> Referred(const tensorflow::NodeDef& node) const;

        // The nodes the ret and control_ret of the function name.
        std::set<std::string> Returned() const;

        // Gives the nodes their new names, and the names in inputs, colocations and
        // the ret of the function: x:1, ^x and mul:z:0 keep the rest.
        void Rename(const Renaming& rename);

        google::protobuf::RepeatedPtrField<tensorflow::NodeDef>* nodes;
        tensorflow::FunctionDef* function = nullptr; // none for the graph
        std::set<std::string> arguments{};

      private:
        // An input with the node it names renamed.
        static std::string Renamed(const std::string& input, const std::string& target);
    };

}
