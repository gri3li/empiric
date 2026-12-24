// One op of TensorFlow as empiric op show prints it: its signature, summary
// and description, the devices of its kernels, its attributes and an example
// of empiric node mk.

#pragma once

#include <string>

#include "cmd/empiric/handlers/op/inner/attr_formatter.h"
#include "cmd/empiric/handlers/op/inner/example_builder.h"
#include "inner/definition/text_formatter.h"
#include "inner/op/registry.h"
#include "inner/op/signature_formatter.h"
#include "inner/text/colorizer.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiric::handlers::op {

    class DetailsPrinter {
      public:
        struct Options {
            bool raw = false; // the OpDef in the text format of protobuf instead
        };

        // What it takes must outlive it.
        DetailsPrinter(
            const ::empiric::inner::op::Registry& registry,
            const ::empiric::inner::op::SignatureFormatter& formatter,
            const ::empiric::inner::text::Colorizer& colorizer,
            const AttrFormatter& attrs,
            const ExampleBuilder& examples,
            const ::empiric::inner::definition::TextFormatter& text_formatter
        )
            : registry_(registry)
            , formatter_(formatter)
            , colorizer_(colorizer)
            , attrs_(attrs)
            , examples_(examples)
            , text_formatter_(text_formatter) {}

        // Prints the op `name` to stdout. Throws std::runtime_error for an op
        // that TensorFlow does not know, with the names near it.
        void Print(const std::string& name, const Options& options) const;

      private:
        std::string Text(const tensorflow::OpDef& def) const;

        const ::empiric::inner::op::Registry& registry_;
        const ::empiric::inner::op::SignatureFormatter& formatter_;
        const ::empiric::inner::text::Colorizer& colorizer_;
        const AttrFormatter& attrs_;
        const ExampleBuilder& examples_;
        const ::empiric::inner::definition::TextFormatter& text_formatter_;
    };

}
