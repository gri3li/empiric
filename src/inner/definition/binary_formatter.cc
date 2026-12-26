#include "inner/definition/binary_formatter.h"

#include "google/protobuf/io/coded_stream.h"
#include "google/protobuf/io/zero_copy_stream_impl_lite.h"
#include "inner/definition/times.h"

namespace empiric::inner::definition {

    std::string BinaryFormatter::Graph(const tensorflow::GraphDef& def) const {
        tensorflow::GraphDef shown = def;
        for (tensorflow::NodeDef& node : *shown.mutable_node()) {
            Times::Remove(node);
        }
        // Not mutable_library() of a graph with none: it would make one.
        if (shown.has_library()) {
            for (tensorflow::FunctionDef& function : *shown.mutable_library()->mutable_function()) {
                for (tensorflow::NodeDef& node : *function.mutable_node_def()) {
                    Times::Remove(node);
                }
            }
        }
        std::string bytes;
        google::protobuf::io::StringOutputStream stream(&bytes);
        google::protobuf::io::CodedOutputStream coded(&stream);
        coded.SetSerializationDeterministic(true);
        shown.SerializeToCodedStream(&coded);
        coded.Trim();

        return bytes;
    }

}
