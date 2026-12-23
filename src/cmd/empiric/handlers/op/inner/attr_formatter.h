// The attributes of an op as text, as empiric op show prints them.

#pragma once

#include <string>

#include "tensorflow/core/framework/attr_value.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiric::handlers::op {

class AttrFormatter {
public:
    // A value of an attribute, as --attr takes it where it can: float, 2,
    // true, "SAME", [1 2], [? 3].
    std::string Value(const tensorflow::AttrValue& value) const;

    // An attribute after its name: its type, what it may be, its default.
    std::string Definition(const tensorflow::OpDef::AttrDef& def) const;
};

} // namespace empiric::cmd::empiric::handlers::op
