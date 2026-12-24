// The value of an attribute from short text, by its type in the OpDef of the
// op, for a command line: T=float, N=2, shape='[? 3]', value='[1 2]'.

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "inner/definition/text_parser.h"
#include "inner/tensor/parser.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"
#include "tensorflow/core/framework/tensor.pb.h"
#include "tensorflow/core/framework/types.pb.h"

namespace empiric::cmd::empiric::inner::attr {

    class Parser {
      public:
        // What it takes must outlive it.
        Parser(
            const ::empiric::inner::tensor::Parser& tensor_parser,
            const ::empiric::inner::definition::TextParser& text_parser
        )
            : tensor_parser_(tensor_parser)
            , text_parser_(text_parser) {}

        // The value of `attr` from `text`:
        //
        //   type          float, int32, DT_FLOAT
        //   int, float    2, 0.5
        //   bool          true, false, 1, 0
        //   string        the text as it is
        //   shape         [2 3], [? 3] (? or -1: unknown), [] (a scalar), ? (no rank)
        //   tensor        text of inner/tensor/: 5, [1 2], [[1 2] [3 4]]
        //   func          the name of a function: f=Double
        //   list(...)     [a b] or a,b of the types above
        //   list(shape)   each shape in brackets or ?, all in brackets: [[] [? 3] ?]
        //
        // and anything, these too, as an AttrValue in braces: '{ func { name: "f" } }'.
        // A tensor has the type of the attribute dtype of `node`; with none, a type
        // guessed from its text, as Python does (int32, float, bool, string). Its
        // values are int_val, float_val..., not the bytes of tensor_content. Throws
        // std::invalid_argument with why.
        tensorflow::AttrValue Parse(
            const tensorflow::OpDef::AttrDef& attr,
            const std::string& text,
            const tensorflow::NodeDef& node
        ) const;

      private:
        // A type: float, int32, DT_FLOAT.
        static tensorflow::DataType TypeOf(const std::string& text);
        // The atoms of a list: "[1 2]", "1,2", "[float, int32]", "[]".
        static std::vector<std::string> Atoms(const std::string& text);
        static int64_t IntOf(const std::string& text);
        static float FloatOf(const std::string& text);
        static bool BoolOf(const std::string& text);
        // A shape: "[2 3]", "[? 3]" or "[-1 3]" for an unknown dimension, "?" for
        // an unknown rank, "[]" for a scalar.
        static tensorflow::TensorShapeProto ShapeOf(const std::string& text);
        // The shapes of a list(shape): each in brackets, or ? for an unknown rank,
        // all in brackets: "[[] [2 3] [? 4] ?]".
        static std::vector<tensorflow::TensorShapeProto> ShapesOf(const std::string& text);
        // The type of a tensor whose type no attribute gives, as Python guesses it:
        // a quote is a string, true or false a bool, a dot or an exponent a float,
        // int32 otherwise.
        static tensorflow::DataType GuessedType(const std::string& text);
        // The TensorProto of `text` in the format of inner/tensor/.
        tensorflow::TensorProto TensorOf(const std::string& text, tensorflow::DataType type) const;
        const ::empiric::inner::tensor::Parser& tensor_parser_;
        const ::empiric::inner::definition::TextParser& text_parser_;
    };

}
