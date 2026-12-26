// A graph as bytes, for the programs that read it: .empiric/graph.pb of a mount
// and the events of TensorBoard. The same graph gives the same bytes.

#pragma once

#include <string>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::inner::definition {

    class BinaryFormatter {
      public:
        // `def` in the binary format of protobuf, without the times of its nodes
        // (Times), as the text of the files has none. A comment is the attribute
        // _comment.
        std::string Graph(const tensorflow::GraphDef& def) const;
    };

}
