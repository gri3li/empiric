// The resources, one of the two sources of truth (docs/architecture.md): what a
// server of TensorFlow holds, such as the values of variables. Nothing is kept
// here: each call makes a small graph for its action and runs it in a session
// of its own on the server.
//
// A resource is given by its name and the node that declares it, as the
// definition has them: a NodeDef of VarHandleOp or VariableV2. This module needs
// only the two, not the definition.

#pragma once

#include <optional>
#include <stdexcept>
#include <string>

#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::resources {

// An action that the resource does not have, such as destroying a VariableV2.
struct Refused : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// The value of the resource `name` that `declaration` declares, on the server
// at `target` ("grpc://localhost:<port>"), as text of tensor/. None if the
// server has no value: never set, or destroyed. Throws tf::Error, and Refused
// for a node that declares no resource.
std::optional<std::string>
Read(const std::string& target, const std::string& name, const tensorflow::NodeDef& declaration);

// Destroys the resource on the server; nothing if there is none. Throws
// tf::Error, and Refused for a VariableV2, which TensorFlow destroys only with
// its whole container.
void Destroy(
    const std::string& target,
    const std::string& name,
    const tensorflow::NodeDef& declaration
);

} // namespace empiric::resources
