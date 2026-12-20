// The attributes of a node from short text, by their types in the OpDef of
// the op, for a command line: T=float, N=2, shape='[? 3]', value='[1 2]'.

#pragma once

#include <string>
#include <vector>

#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"
#include "tensorflow/core/framework/tensor.pb.h"
#include "tensorflow/core/framework/types.pb.h"

namespace empiric::attr {

// The OpDef of `op`, from the registry of TensorFlow. Throws
// std::runtime_error for an op it does not know, "no op X in TensorFlow",
// then a line "hint:" with the ops of SimilarOps().
tensorflow::OpDef OpDefOf(const std::string& op);

// The OpDef of `op` in a graph: the signature of its function of that name,
// which is an OpDef, or else of the registry, as OpDefOf(op). So a node that
// calls a function is made and changed as one of an op.
tensorflow::OpDef OpDefOf(const std::string& op, const tensorflow::GraphDef& graph);

// An input of a node of the body of `function` as TensorFlow has it there,
// from the short forms of the graph: `mul` is its first output, `mul:1` its
// second, by the outputs of its op, as `mul:z:0`; `^mul`, an argument such as
// `x`, and an input in the form of a body are kept. Throws std::runtime_error
// for an output the node has not.
std::string
BodyInput(const tensorflow::GraphDef& graph, const std::string& function, const std::string& input);

// All the ops of the registry of TensorFlow, internal ones too, in the order
// of the registry.
tensorflow::OpList AllOps();

// The devices that `op` has a kernel for, such as CPU and GPU, each once, by
// name; none for an op that no device runs, such as PyFunc here.
std::vector<std::string> Devices(const std::string& op);

// The ops of TensorFlow whose names are near `op`, for a typo or a case:
// matmul gives MatMul. At most 5, the nearest first; none starts with _.
std::vector<std::string> SimilarOps(const std::string& op);

// Sets in `node`, of the body of `function`, the attributes of Inferred()
// that it has not, as TensorFlow infers them in a graph and not in a body:
// a type from the type of an input, N and a list of types from the count of
// the inputs. The type of an input is of the signature, for an argument, or
// of the OpDef and the attributes of the node, for an output. What cannot be
// told is left for the check to refuse.
void InferInBody(
    tensorflow::NodeDef& node,
    const tensorflow::OpDef& def,
    const tensorflow::GraphDef& graph,
    const std::string& function
);

// Sets in `node` each attribute of `pairs`, "name=value", read by the type of
// the attribute in `def`:
//
//   type          float, int32, DT_FLOAT
//   int, float    2, 0.5
//   bool          true, false, 1, 0
//   string        the text as it is
//   shape         [2 3], [? 3] (? or -1: unknown), [] (a scalar), ? (no rank)
//   tensor        text of src/lib/tensor/: 5, [1 2], [[1 2] [3 4]]
//   list(...)     [a b] or a,b of the types above
//
// and anything, these too, as an AttrValue in braces: '{ func { name: "f" } }'.
// A tensor comes after the others and has the type of the attribute dtype of
// the node; with none, a type guessed from its text, as Python does (int32,
// float, bool, string), which sets dtype too, if the op has it. Its values are
// int_val, float_val..., not the bytes of tensor_content. Throws
// std::invalid_argument, "name: why", and leaves the attributes before it set.
//
// A dtype that changes, with no tensor given, converts the tensors of the
// node to it (Convert()), so a Const does not say one type and hold another.
// Returns the type it guessed for a tensor, DT_INVALID if none.
tensorflow::DataType
Set(tensorflow::NodeDef& node, const tensorflow::OpDef& def, const std::vector<std::string>& pairs);

// `tensor` of the type `type`, its shape and values kept: int32 [1 2] gives
// float [1 2]. Numbers and bools only; a value that is not one of `type`,
// such as 1.5 to int32, throws std::invalid_argument.
tensorflow::TensorProto Convert(const tensorflow::TensorProto& tensor, tensorflow::DataType type);

// The attributes of `def` that TensorFlow infers from the inputs: the types
// and the sizes of its arguments, such as T and N of AddN.
std::vector<std::string> Inferred(const tensorflow::OpDef& def);

} // namespace empiric::attr
