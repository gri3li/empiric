// One function on stdout, as empiric fn show prints it, as op show tells an
// op: its signature, its summary and description when it has them, its file,
// then its parts: its inputs and outputs, each with its type and description,
// the ret, what calls it, and its body, the files of its nodes with their ops.
//
//   SquareOf(x: float) -> y: float
//
//     The square of a number.
//
//   file  library/SquareOf/function.pbtxt
//
//   inputs
//     x  float  A number.
//
//   outputs
//     y  float  Its square.
//
//   ret
//     y  mul:z:0
//
//   calls
//     nodes/y.pbtxt
//
//   body
//     library/SquareOf/nodes/mul.pbtxt  Mul

#pragma once

#include <string>
#include <utility>
#include <vector>

#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/node_file.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/definition/function_editor.h"
#include "inner/op/signature_formatter.h"
#include "inner/text/colorizer.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

    class DetailsPrinter {
      public:
        // What it takes must outlive it.
        DetailsPrinter(
            const Reader& reader,
            const ::empiric::inner::op::SignatureFormatter& formatter,
            const ::empiric::inner::text::Colorizer& colorizer,
            const inner::client::Locator& locator,
            const inner::client::Reader& mount_reader,
            const inner::client::PathFormatter& paths,
            const ::empiric::inner::definition::FunctionEditor& function_editor
        )
            : reader_(reader)
            , formatter_(formatter)
            , colorizer_(colorizer)
            , locator_(locator)
            , mount_reader_(mount_reader)
            , paths_(paths)
            , function_editor_(function_editor) {}

        // Prints the function `name`, its name in the mount of the current
        // directory or its path, library/<f>. Throws std::runtime_error when there
        // is none.
        void Print(const std::string& name) const;

      private:
        // A part: a heading, then its lines, each after two spaces; - for none.
        std::string Part(const std::string& heading, const std::vector<std::string>& lines) const;

        // The arguments as lines: the name, its type painted, then its
        // description, if it has one, the lines of a long one under its first.
        std::vector<std::string> ArgLines(
            const google::protobuf::RepeatedPtrField<tensorflow::OpDef::ArgDef>& args
        ) const;

        // Pairs as lines of two columns, the first as wide as the longest.
        std::vector<std::string> Columns(
            const std::vector<std::pair<std::string, std::string>>& pairs
        ) const;

        const Reader& reader_;
        const ::empiric::inner::op::SignatureFormatter& formatter_;
        const ::empiric::inner::text::Colorizer& colorizer_;
        const inner::client::Locator& locator_;
        const inner::client::Reader& mount_reader_;
        const inner::client::PathFormatter& paths_;
        const ::empiric::inner::definition::FunctionEditor& function_editor_;
    };

}
