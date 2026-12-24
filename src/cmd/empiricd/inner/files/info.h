// What a mount is, beside its graph: the files of .empiric/ (layout::kInfo).

#pragma once

#include <string>
#include <vector>

namespace empiric::cmd::empiricd::inner::files {

    struct Info {
        std::string server; // the address of its server, grpc://127.0.0.1:1561
        std::string logdir; // the directory of its events of TensorBoard
        std::vector<std::string> op_libraries; // of --op-library, absolute paths
    };

}
