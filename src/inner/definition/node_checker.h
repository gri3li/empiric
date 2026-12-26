// The check of a node by itself, whatever the rest of the graph is: what is
// wrong here no change of another node mends. Whether it fits the nodes that it
// names is not asked.

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "tensorflow/core/framework/node_def.pb.h"
#include "tensorflow/core/framework/op.h"
#include "tensorflow/core/framework/op_def.pb.h"
#include "tensorflow/core/framework/tensor.pb.h"
#include "tensorflow/core/framework/types.pb.h"

namespace empiric::inner::definition {

    class NodeChecker {
      public:
        // What is wrong with `node`, none if nothing is: an op that `ops` has not
        // got, an attribute that is not of the op, though TensorFlow ignores it, one
        // of a wrong value, a tensor whose numbers are of another type than it says,
        // which TensorFlow reads as 0, one that is missing and that neither a default nor the
        // inputs tell, a wrong count of inputs. In a body, `body`, an input is not of
        // the form of the graph, x:1, and is not looked at.
        std::vector<std::string> Check(
            const tensorflow::NodeDef& node,
            const tensorflow::OpRegistryInterface& ops,
            bool body
        ) const;

      private:
        static void CheckAttributes(
            const tensorflow::NodeDef& node,
            const tensorflow::OpDef& op,
            std::vector<std::string>& wrong
        );
        static void CheckTensor(
            const std::string& name,
            const tensorflow::TensorProto& tensor,
            std::vector<std::string>& wrong
        );
        // The field of a TensorProto that has the numbers of a tensor of `type`; ""
        // for a type that is not looked at.
        static std::string ValueField(tensorflow::DataType type);
        static void CheckCount(
            const tensorflow::NodeDef& node,
            const tensorflow::OpDef& op,
            std::vector<std::string>& wrong
        );
        // How many inputs `arg` is; none if its attribute is not there yet.
        static std::optional<int> Size(
            const tensorflow::NodeDef& node,
            const tensorflow::OpDef::ArgDef& arg
        );
        // Whether `input` of a node of the graph is x, x:1 or ^x.
        static bool IsInput(const std::string& input);
    };

}
