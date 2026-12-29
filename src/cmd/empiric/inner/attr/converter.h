// A tensor of one type made into another, for a new dtype: TensorFlow does not
// check that the value of a Const matches its dtype when it builds the graph,
// only when it runs it.

#pragma once

#include <string>

#include "tensorflow/core/framework/tensor.pb.h"
#include "tensorflow/core/framework/types.pb.h"

namespace empiric::cmd::empiric::inner::attr {

    class Converter {
      public:
        // `tensor` of the type `type`, its shape and values kept: int32 [1 2]
        // gives float [1 2]. Numbers and bools only; a value that is not one of
        // `type`, such as 1.5 to int32 or 300 to uint8, throws std::invalid_argument.
        tensorflow::TensorProto Convert(
            const tensorflow::TensorProto& tensor,
            tensorflow::DataType type
        ) const;

      private:
        // Whether the integer type `type` has the value `v`.
        static bool Fits(double v, tensorflow::DataType type);

        // `v` as the shortest text that reads back as it: 1.5, not 1.500000.
        static std::string Shortest(double v);
    };

}
