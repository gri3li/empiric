// A node of the body of a function, as TensorFlow has it there.

#pragma once

#include <string>

#include "cmd/empiric/inner/attr/op_def_reader.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"
#include "tensorflow/core/framework/types.pb.h"

namespace empiric::cmd::empiric::inner::attr {

    class BodyBuilder {
      public:
        // `op_defs` must outlive the builder.
        explicit BodyBuilder(const OpDefReader& op_defs)
            : op_defs_(op_defs) {}

        // An input of a node of the body of `function` from the short forms of the
        // graph: `mul` is its first output, `mul:1` its second, by the outputs of
        // its op, as `mul:z:0`; `^mul`, an argument such as `x`, and an input in
        // the form of a body are kept. Throws std::runtime_error for an output the
        // node has not.
        std::string Input(
            const tensorflow::GraphDef& graph,
            const std::string& function,
            const std::string& input
        ) const;

        // Sets in `node`, of the body of `function`, the attributes of
        // op::Registry::Inferred() that it has not, as TensorFlow infers them in a
        // graph and not in a body: a type from the type of an input, N and a list
        // of types from the count of the inputs. The type of an input is of the
        // signature, for an argument, or of the OpDef and the attributes of the
        // node, for an output. What cannot be told is left for the check to refuse.
        void Infer(
            tensorflow::NodeDef& node,
            const tensorflow::OpDef& def,
            const tensorflow::GraphDef& graph,
            const std::string& function
        ) const;

      private:
        // The type of the input `input` of a node of the body `body`: of the
        // signature for an argument, of the outputs of a node for mul:z:0.
        // DT_INVALID when it cannot be told.
        tensorflow::DataType InputType(
            const tensorflow::GraphDef& graph,
            const tensorflow::FunctionDef& body,
            const std::string& input
        ) const;

        const OpDefReader& op_defs_;
    };

}
