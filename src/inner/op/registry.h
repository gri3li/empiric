// The ops that TensorFlow knows, from the registry of the library that is
// loaded: no graph and no server are needed. The functions of a graph are not
// here: they are of its library.

#pragma once

#include <string>
#include <vector>

#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::inner::op {

    class Registry {
      public:
        // All the ops, internal ones too, such as _Send, in the order of the
        // registry.
        tensorflow::OpList All() const;

        // The op `name`. Throws std::runtime_error for one that TensorFlow does
        // not know, "no op X in TensorFlow", then a line "hint:" with the ops of
        // Similar().
        tensorflow::OpDef Get(const std::string& name) const;

        // Whether `name` is an op, which a function cannot be named as.
        bool Has(const std::string& name) const;

        // The devices that the op `name` has a kernel for, such as CPU and GPU,
        // each once, by name, but those of XLA; none for an op that no device runs, such as PyFunc.
        std::vector<std::string> Devices(const std::string& name) const;

        // The attributes of `def` that TensorFlow infers from the inputs: the
        // types and the sizes of its arguments, such as T and N of AddN.
        static std::vector<std::string> Inferred(const tensorflow::OpDef& def);

      private:
        // `text` in lower case.
        static std::string Lower(std::string text);

        // The edit distance of `a` and `b`, of Levenshtein.
        static size_t Distance(const std::string& a, const std::string& b);

        // The ops whose names are near `name`, for a typo or a case: matmul gives
        // MatMul. At most 5, the nearest first; none starts with _.
        std::vector<std::string> Similar(const std::string& name) const;
    };

}
