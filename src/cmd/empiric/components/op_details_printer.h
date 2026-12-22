// One op of TensorFlow as empiric op show prints it: its signature, summary
// and description, the devices of its kernels, its attributes and an example
// of empiric node mk.

#pragma once

#include <string>

#include "cmd/empiric/components/op_signature_formatter.h"
#include "components/op_registry.h"
#include "components/text_colorizer.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric {

class OpDetailsPrinter {
public:
    struct Options {
        bool raw = false; // the OpDef in the text format of protobuf instead
    };

    // All three must outlive the printer.
    OpDetailsPrinter(
        const OpRegistry& registry,
        const OpSignatureFormatter& formatter,
        const TextColorizer& colorizer
    )
        : registry_(registry)
        , formatter_(formatter)
        , colorizer_(colorizer) {}

    // Prints the op `name` to stdout. Throws std::runtime_error for an op
    // that TensorFlow does not know, with the names near it.
    void Print(const std::string& name, const Options& options) const;

private:
    std::string Text(const tensorflow::OpDef& def) const;

    const OpRegistry& registry_;
    const OpSignatureFormatter& formatter_;
    const TextColorizer& colorizer_;
};

} // namespace empiric
