#include "inner/definition/binary_formatter.h"

#include "google/protobuf/io/coded_stream.h"
#include "google/protobuf/io/zero_copy_stream_impl_lite.h"

namespace empiric::inner::definition {

    std::string BinaryFormatter::Graph(const tensorflow::GraphDef& def) const {
        std::string bytes;
        google::protobuf::io::StringOutputStream stream(&bytes);
        google::protobuf::io::CodedOutputStream coded(&stream);
        coded.SetSerializationDeterministic(true);
        def.SerializeToCodedStream(&coded);
        coded.Trim();

        return bytes;
    }

}
