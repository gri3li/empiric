// The sum of an output that empiric node run --stat prints in place of its
// value: a probe (src/lib/probe) sums it up on the server, and only the sum
// comes to the client, a line an output:
//
//   market/sigma:0  type double  shape [9900]  size 9900  min 0.0014  max 0.96  mean 0.17  nan 0  inf 0
//
// With --color, the labels as they are, the values painted, - faint
// (src/lib/style).

#pragma once

#include <string>
#include <vector>

#include "probe/probe.h"
#include "tensorflow/c/c_api.h"

namespace empiric::stat {

// The modes of --stat: those of the probes but no-tensor, which sums nothing
// up, and numerics, ours, the default.
const std::vector<probe::Mode>& Modes();

// The mode of --stat when it has no value: numerics.
extern const char kDefault[];

// The line of the output `name` from the fields of its sum.
std::string Line(const std::string& name, const std::vector<probe::Field>& fields);

// The line of an output that `mode` does not take, a string for numerics:
// its type, told by the graph, and why there is no sum.
std::string Untaken(const std::string& name, TF_DataType type, const std::string& mode);

} // namespace empiric::stat
