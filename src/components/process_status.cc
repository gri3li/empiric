#include "components/process_status.h"

#include <string>
#include <vector>

namespace empiric {

const std::vector<std::string>& ProcessStatus::Fields(Kind kind) {
    static const std::vector<std::string> mount =
        {"state", "pid", "listen", "graph", "mount", "logdir", "log"};
    static const std::vector<std::string> board = [] {
        std::vector<std::string> fields = mount;
        fields.insert(fields.end(), {"samples", "purge", "reload", "title"});
        return fields;
    }();
    return kind == Kind::kMount ? mount : board;
}

} // namespace empiric
