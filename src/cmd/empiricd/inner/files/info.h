// What a mount is, beside its graph: the files of .empiric/ (layout::kInfo).

#pragma once

#include <string>
#include <vector>

#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiricd::inner::files {

    // A library of custom ops that is loaded, of --op-library.
    struct OpLibrary {
        std::string name; // its directory in .empiric/ops/
        std::string path; // absolute
        tensorflow::OpList ops;
    };

    struct Info {
        std::string server; // the address of its server, grpc://127.0.0.1:1561
        std::string logdir; // the directory of its events of TensorBoard
        std::vector<OpLibrary> op_libraries; // in the order of --op-library
    };

}
