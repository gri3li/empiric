// The text of one op of TensorFlow, as empiric op show prints it and a file of
// .empiric/ops/ has it: its signature, summary and description, the devices of
// its kernels, its attributes and an example of empiric node mk.

#pragma once

#include <string>

#include "inner/op/attr_formatter.h"
#include "inner/op/example_builder.h"
#include "inner/op/registry.h"
#include "inner/op/signature_formatter.h"
#include "inner/text/colorizer.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::inner::op {

    class DetailsFormatter {
      public:
        // What it takes must outlive it.
        DetailsFormatter(
            const Registry& registry,
            const SignatureFormatter& formatter,
            const text::Colorizer& colorizer,
            const AttrFormatter& attrs,
            const ExampleBuilder& examples
        )
            : registry_(registry)
            , formatter_(formatter)
            , colorizer_(colorizer)
            , attrs_(attrs)
            , examples_(examples) {}

        // The text of `def`, with the line break of its last line.
        std::string Format(const tensorflow::OpDef& def) const;

      private:
        const Registry& registry_;
        const SignatureFormatter& formatter_;
        const text::Colorizer& colorizer_;
        const AttrFormatter& attrs_;
        const ExampleBuilder& examples_;
    };

}
