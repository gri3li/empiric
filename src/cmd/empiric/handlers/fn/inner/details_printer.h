// Functions on stdout as empiric fn show prints them, one after another, as
// node show prints nodes: the block of the fields of a function, then its
// parts, an empty line between functions; or, with --field, a line of values
// per function, or per node of the parts given.
//
//   name         SquareOf
//   signature    (x: float) -> y: float
//   file         library/SquareOf/function.pbtxt
//   description  The square of a number.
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
//   callers
//     nodes/y.pbtxt  SquareOf
//
//   body
//     library/SquareOf/nodes/mul.pbtxt  Mul

#pragma once

#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/definition/function_editor.h"
#include "inner/op/signature_formatter.h"
#include "inner/text/colorizer.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

    class DetailsPrinter {
      public:
        struct Options {
            std::set<std::string> parts; // of kParts; none for all
            std::vector<std::string> fields; // of --field
        };

        // The parts, in the order they are printed, and those of nodes.
        static const std::vector<std::string> kParts;
        static const std::vector<std::string> kNodeParts;

        // The fields of a function, and of a node of kNodeParts.
        static const std::vector<std::string> kFields;
        static const std::vector<std::string> kNodeFields;

        // What it takes must outlive it.
        DetailsPrinter(
            const Reader& reader,
            const ::empiric::inner::op::SignatureFormatter& formatter,
            const ::empiric::inner::text::Colorizer& colorizer,
            const inner::client::Locator& locator,
            const inner::client::Reader& mount_reader,
            const inner::client::PathFormatter& paths,
            const ::empiric::inner::definition::FunctionEditor& function_editor,
            Options options
        )
            : reader_(reader)
            , formatter_(formatter)
            , colorizer_(colorizer)
            , locator_(locator)
            , mount_reader_(mount_reader)
            , paths_(paths)
            , function_editor_(function_editor)
            , options_(std::move(options)) {}

        // Prints the function of `path`, library/<f>. Throws std::runtime_error when
        // there is none.
        void Print(const std::string& path);

      private:
        using Role = ::empiric::inner::text::Colorizer::Role;

        // A function of a graph, and how to name the files of its mount.
        struct Function {
            const tensorflow::GraphDef& def;
            const tensorflow::FunctionDef& function;
            std::filesystem::path root;
            bool relative;
        };

        // A node by its values: name, op, file, - for none.
        using Node = std::map<std::string, std::string>;

        // The graph of the mount at `root`, read once, so that all is of one version.
        const tensorflow::GraphDef& Graph(const std::filesystem::path& root);

        // The value of a field of kFields, - for none.
        std::string Value(const Function& f, const std::string& field) const;

        // The nodes of a part of kNodeParts.
        std::vector<Node> Nodes(const Function& f, const std::string& part) const;

        // What calls it, by the name of the area and the node. A gradient, of the
        // graph file alone, has only a name.
        std::vector<Node> Callers(const Function& f) const;

        std::vector<Node> Body(const Function& f) const;

        // With --field: a line for the function or for each node of the parts given.
        void PrintValues(const Function& f);

        // A line of values, once for each `key`.
        void PrintLine(const std::string& key, const std::vector<std::string>& values);

        // A line of the block of fields, the lines of a long value under its first.
        std::string Field(const std::string& field, const std::string& value) const;

        // The lines of a part, not indented.
        std::vector<std::string> Lines(const Function& f, const std::string& part) const;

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
        Options options_;
        std::map<std::filesystem::path, tensorflow::GraphDef> graphs_; // by root
        std::set<std::string> printed_; // the lines of --field
        bool first_ = true; // no block yet
    };

}
