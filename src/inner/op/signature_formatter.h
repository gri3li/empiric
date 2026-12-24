// The text of the signature of an op, or of a function, which is one too, as
// empiric op show, fn show and fn ls print it.

#pragma once

#include <string>

#include "inner/text/colorizer.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::inner::op {

    class SignatureFormatter {
      public:
        // `colorizer` must outlive the formatter.
        explicit SignatureFormatter(const text::Colorizer& colorizer)
            : colorizer_(colorizer) {}

        // The type of an argument, not painted: T, float, N * T, a list Tlist,
        // ref T.
        std::string ArgType(const tensorflow::OpDef::ArgDef& arg) const;

        // The signature without the name, not painted: (x: float, k: int32) ->
        // y: float.
        std::string Signature(const tensorflow::OpDef& signature) const;

        // The line of the signature, `name(a: T, b: T) -> c: T`, then the summary
        // and the description, if it has them, each after an empty line. The name
        // is the title, the types are values, the names of the arguments are as
        // they are, and what only draws the line, ( ) -> and commas, is faint.
        std::string Head(const std::string& name, const tensorflow::OpDef& signature) const;

      private:
        // A text with each line after `indent`.
        static std::string Indented(const std::string& text, const std::string& indent);

        // The arguments as `a: T, b: T`.
        std::string Args(
            const google::protobuf::RepeatedPtrField<tensorflow::OpDef::ArgDef>& args
        ) const;

        const text::Colorizer& colorizer_;
    };

}
