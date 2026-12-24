// The attributes of an op as text, as empiric op show prints them.

#pragma once

#include <string>

#include "inner/definition/text_formatter.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiric::handlers::op {

    class AttrFormatter {
      public:
        // What it takes must outlive it.
        explicit AttrFormatter(const ::empiric::inner::definition::TextFormatter& text_formatter)
            : text_formatter_(text_formatter) {}

        // A value of an attribute, as --attr takes it where it can: float, 2,
        // true, "SAME", [1 2], [? 3].
        std::string Value(const tensorflow::AttrValue& value) const;

        // An attribute after its name: its type, what it may be, its default.
        std::string Definition(const tensorflow::OpDef::AttrDef& def) const;

      private:
        const ::empiric::inner::definition::TextFormatter& text_formatter_;
    };

}
