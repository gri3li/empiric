#include "inner/definition/times.h"

namespace empiric::inner::definition {

bool Times::IsName(const std::string& name) {
    return name == kBirthTime || name == kModifyTime || name == kChangeTime;
}

Times Times::Of(const tensorflow::NodeDef& node, int64_t fallback) {
    const auto time = [&](const char* name) {
        const auto it = node.attr().find(name);
        return it == node.attr().end() ? fallback : it->second.i();
    };
    return {time(kBirthTime), time(kModifyTime), time(kChangeTime)};
}

} // namespace empiric::inner::definition
