#include "cmd/empiric/inner/process/status.h"

#include <string>
#include <vector>

namespace empiric::cmd::empiric::inner::process {

const std::vector<std::string>& Status::Fields(Kind kind) {
    static const std::vector<std::string> mount =
        {"state", "pid", "listen", "graph", "mount", "logdir", "log"};
    static const std::vector<std::string> board = [] {
        std::vector<std::string> fields = mount;
        fields.insert(fields.end(), {"samples", "purge", "reload", "title"});
        return fields;
    }();
    return kind == Kind::kMount ? mount : board;
}

} // namespace empiric::cmd::empiric::inner::process
