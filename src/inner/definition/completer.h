// The attributes that the inputs of a node tell, filled in where a node is
// written without them: a type, such as T of Mul, the count of a list, such as N
// of AddN, and a list of types. TensorFlow infers them for a node added alone
// (Checked::Extend()), and refuses a whole GraphDef that has not got them.
//
// A node gets a type as soon as one of its inputs has it, and then those that
// take it are looked at again. So the order of the nodes does not matter, and a
// loop needs no care: its Merge has the type of the input from out of the loop.

#pragma once

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::inner::definition {

    class Completer {
      public:
        // Fills in the nodes of `def`, of the graph and of the bodies. An attribute
        // that is there stays, a wrong one too. What cannot be told, as of an
        // unknown op, an input of no node or two lists of no size, is left for
        // Checked to refuse.
        void Complete(tensorflow::GraphDef& def) const;

      private:
        // The nodes of the graph, or of one body, while they are filled in.
        class Nodes;
    };

}
