// The inputs of a node, as the GraphDef writes them: x, x:1, ^x, and mul:z:0
// in the body of a function, where x is an argument.

#pragma once

#include <string>

namespace empiric::inner::definition {

struct Input {
    // The node or argument of an input: "x" for "x", "x:1", "^x", and "mul" for
    // "mul:z:0" in the body of a function.
    static std::string Node(const std::string& input);

    // Whether an input in the body of a function is an argument: "x", not
    // "mul:z:0" or "^x".
    static bool IsArgument(const std::string& input);
};

} // namespace empiric::inner::definition
