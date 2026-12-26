#include "inner/definition/times.h"

#include <chrono>

namespace empiric::inner::definition {

    int64_t Times::Now() {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(
                   std::chrono::system_clock::now().time_since_epoch()
        )
            .count();
    }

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

    void Times::Remove(tensorflow::NodeDef& node) {
        for (const char* name : {kBirthTime, kModifyTime, kChangeTime}) {
            node.mutable_attr()->erase(name);
        }
    }

}
