// Something wrong with a graph.

#pragma once

#include <string>

#include "inner/layout/location.h"

namespace empiric::cmd::empiric::inner::graph {

    struct Problem {
        std::string function; // whose body the node is of, "" for the graph
        std::string node; // "" for one of the graph or of the function
        std::string message;
        // Of the node itself, whatever the rest of the graph is; otherwise of what
        // it names, which a change of another node may mend.
        bool own = false;

        // The file it is of, from the root of the mount: nodes/y.pbtxt, or nodes for
        // one of the graph.
        std::string File() const {
            using ::empiric::inner::layout::Location;
            if (!node.empty()) {
                return Location::NodePath(function, node);
            }

            return function.empty()
                ? "nodes"
                : Location::FunctionPath(function) + "/" + Location::kFunctionFile;
        }

        // "nodes/y.pbtxt: no node gone".
        std::string Text() const { return File() + ": " + message; }

        bool operator==(const Problem&) const = default;
    };

}
