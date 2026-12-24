// Sets the attributes of a node from name=value.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/inner/attr/converter.h"
#include "cmd/empiric/inner/attr/parser.h"
#include "tensorflow/core/framework/node_def.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"
#include "tensorflow/core/framework/types.pb.h"

namespace empiric::cmd::empiric::inner::attr {

    class Editor {
      public:
        // `parser` and `converter` must outlive the editor.
        Editor(const Parser& parser, const Converter& converter)
            : parser_(parser)
            , converter_(converter) {}

        // Sets in `node` each attribute of `pairs`, read by its type in `def`
        // (Parser). A tensor comes after the others, so its dtype is known; with no
        // dtype, the one guessed from its text sets dtype too, if the op has it.
        // Throws std::invalid_argument, "name: why", and leaves the attributes
        // before it set.
        //
        // A dtype that changes, with no tensor given, converts the tensors of the
        // node to it (Converter), so a Const does not say one type and hold another.
        // Returns the type it guessed for a tensor, DT_INVALID if none.
        tensorflow::DataType Set(
            tensorflow::NodeDef& node,
            const tensorflow::OpDef& def,
            const std::vector<std::string>& pairs
        ) const;

      private:
        static const tensorflow::OpDef::AttrDef* Find(
            const tensorflow::OpDef& def,
            const std::string& name
        );

        const Parser& parser_;
        const Converter& converter_;
    };

}
