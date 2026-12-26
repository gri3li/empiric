// A program for the tests of the classes of src/inner/definition/ that no
// command shows yet; build_program of lib/lib.sh makes it.
//
//   definition cut <graph>        the graph without the attributes that the
//                                 inputs of its nodes tell
//   definition import <graph>     whether TensorFlow accepts it
//   definition complete <graph>   the graph with them filled in

#include <exception>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include "inner/definition/checked.h"
#include "inner/definition/completer.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"
#include "tensorflow/core/framework/function.h"
#include "tensorflow/core/framework/op.h"

namespace definition = empiric::inner::definition;

static tensorflow::GraphDef Read(const std::string& file) {
    std::ifstream in(file);

    return definition::TextParser().Graph(
        std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>())
    );
}

static void Cut(
    google::protobuf::RepeatedPtrField<tensorflow::NodeDef>& nodes,
    const tensorflow::FunctionLibraryDefinition& ops
) {
    for (tensorflow::NodeDef& node : nodes) {
        const tensorflow::OpDef* op = nullptr;
        if (!ops.LookUpOpDef(node.op(), &op).ok()) {
            continue;
        }
        for (const auto& arg : op->input_arg()) {
            for (const std::string& attr :
                 {arg.type_attr(), arg.number_attr(), arg.type_list_attr()}) {
                node.mutable_attr()->erase(attr);
            }
        }
    }
}

int main(int argc, char** argv) {
    const std::vector<std::string> args(argv + 1, argv + argc);
    try {
        tensorflow::GraphDef def = Read(args.at(1));
        if (args[0] == "cut") {
            const tensorflow::FunctionLibraryDefinition ops(
                tensorflow::OpRegistry::Global(),
                def.library()
            );
            Cut(*def.mutable_node(), ops);
            if (def.has_library()) {
                for (auto& function : *def.mutable_library()->mutable_function()) {
                    Cut(*function.mutable_node_def(), ops);
                }
            }
        } else if (args[0] == "import") {
            const definition::Checked checked(def);

            return 0;
        } else {
            definition::Completer().Complete(def);
        }
        std::cout << definition::TextFormatter().Graph(def);
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";

        return 2;
    }
}
