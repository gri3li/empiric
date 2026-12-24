// Destroys a resource on a server.

#pragma once

#include <string>

#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::cmd::empiricd::inner::resources {

    class Remover {
      public:
        // Destroys the resource `name` that `declaration` declares, on the server
        // at `target`; nothing if there is none. A destroyed iterator must be made
        // again (MakeIterator) before a client reads from it. Throws tf::Error, and
        // Refused for a VariableV2, which TensorFlow destroys only with its whole
        // container.
        void Remove(
            const std::string& target,
            const std::string& name,
            const tensorflow::NodeDef& declaration
        ) const;
    };

}
