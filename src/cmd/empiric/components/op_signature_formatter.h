// The text of the signature of an op, or of a function, which is one too, as
// empiric op show and fn show print it.

#pragma once

#include <string>

#include "components/text_colorizer.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric {

class OpSignatureFormatter {
public:
    // `colorizer` must outlive the formatter.
    explicit OpSignatureFormatter(const TextColorizer& colorizer)
        : colorizer_(colorizer) {}

    // The type of an argument, not painted: T, float, N * T, a list Tlist,
    // ref T.
    std::string ArgType(const tensorflow::OpDef::ArgDef& arg) const;

    // The line of the signature, `name(a: T, b: T) -> c: T`, then the summary
    // and the description, if it has them, each after an empty line. The name
    // is the title, the types are values, the names of the arguments are as
    // they are, and what only draws the line, ( ) -> and commas, is faint.
    std::string Head(const std::string& name, const tensorflow::OpDef& signature) const;

private:
    // The arguments as `a: T, b: T`.
    std::string
    Args(const google::protobuf::RepeatedPtrField<tensorflow::OpDef::ArgDef>& args) const;

    const TextColorizer& colorizer_;
};

} // namespace empiric
