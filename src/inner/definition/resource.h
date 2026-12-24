// The resources a graph declares (docs/architecture.md), the only link from the
// definition to them: those that live on the server until destroyed, not the
// resources of a session.

#pragma once

#include <optional>
#include <string>

#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::inner::definition {

    struct Resource {
        // The name of the resource that `node` declares: its shared_name, or
        // without one the name of the node for a variable (VarHandleOp, VariableV2)
        // and for a table with use_node_name_sharing (HashTableV2,
        // MutableHashTableV2, MutableHashTableOfTensorsV2). An iterator
        // (IteratorV2, Iterator) needs a shared_name. None for other nodes, and for
        // a resource of its session only, such as a table or an iterator with no
        // shared_name.
        static std::optional<std::string> Name(const tensorflow::NodeDef& node);
    };

}
