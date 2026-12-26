// A function made of the nodes of a scope of the graph, and a node that calls
// it in their place, as a refactoring "extract function" of a program:
//
//   nodes/dense/MatMul.pbtxt ...   ->   library/Dense/nodes/MatMul.pbtxt ...
//                                       nodes/dense.pbtxt, op: "Dense"
//
// The inputs from out of the scope become the arguments of the function, and
// the outputs taken out of it its outputs, with the types TensorFlow infers;
// the nodes that took them take the call. A control input from out of the
// scope goes to the call, and one on a node of the scope from out of it
// becomes one on the call. What a function cannot hold stays in the graph,
// with its file: a placeholder, a node that declares a resource, such as a
// variable, and a node with an input or output of a reference, such as
// Assign: its output comes in as an argument.

#pragma once

#include <set>
#include <string>

#include "cmd/empiric/handlers/fn/inner/extraction.h"
#include "cmd/empiric/inner/attr/body_builder.h"
#include "cmd/empiric/inner/graph/part_extractor.h"
#include "inner/definition/checked.h"
#include "inner/definition/completer.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

    class ScopeExtractor {
      public:
        // What it takes must outlive it.
        ScopeExtractor(
            const inner::attr::BodyBuilder& bodies,
            const inner::graph::PartExtractor& parts,
            const ::empiric::inner::definition::Completer& completer
        )
            : bodies_(bodies)
            , parts_(parts)
            , completer_(completer) {}

        // The nodes of `scope` of `def` made into the function `function`, called
        // by the node `call` in their place. Throws std::runtime_error with why it
        // cannot be: no node to move, or a node out of the scope between two of it,
        // which would make a cycle through the call. TensorFlow has to accept the
        // scope and what it needs, as it tells the types; the rest may be broken.
        Extraction Extract(
            const tensorflow::GraphDef& def,
            const std::string& scope,
            const std::string& function,
            const std::string& call
        ) const;

        // A name of an argument or an output of a function, as TensorFlow takes
        // it, [a-z][a-z0-9_]*, from `text`, and not one of `taken`, which it joins.
        std::string ArgName(const std::string& text, std::set<std::string>& taken) const;

      private:
        // An output of a node, as an input names it: the node and the index; a
        // control input has none, -1.
        struct Output {
            std::string node;
            int index;
        };

        static Output OutputOf(const std::string& input);

        // An input of the graph to `node`, output `index`: x for 0, x:1 for others.
        static std::string InputOf(const std::string& node, int index);

        // Whether `node` stays in the graph: a function cannot hold it.
        static bool StaysOut(
            const tensorflow::NodeDef& node,
            const ::empiric::inner::definition::Checked& checked
        );

        const inner::attr::BodyBuilder& bodies_;
        const inner::graph::PartExtractor& parts_;
        const ::empiric::inner::definition::Completer& completer_;
    };

}
