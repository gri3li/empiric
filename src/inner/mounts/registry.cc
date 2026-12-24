#include "inner/mounts/registry.h"

#include <cctype>
#include <fstream>
#include <sstream>

namespace empiric::inner::mounts {

    std::vector<Mount> Registry::List() const {
        std::vector<Mount> mounts;
        std::ifstream lines("/proc/self/mounts");
        std::string line;
        while (std::getline(lines, line)) {
            std::istringstream fields(line);
            std::string source, target, type;
            if (fields >> source >> target >> type && type == Mount::kType) {
                mounts.push_back({Unescape(source), Unescape(target)});
            }
        }

        return mounts;
    }

    std::optional<Mount> Registry::Find(const std::string& dir) const {
        for (const Mount& mount : List()) {
            if (mount.dir == dir) {
                return mount;
            }
        }

        return std::nullopt;
    }

    std::optional<Mount> Registry::Resolve(const std::string& name) const {
        const std::string path = Mount::Path(name);
        for (const Mount& mount : List()) {
            if (mount.dir == path) {
                return mount;
            }
        }
        // A graph as empiricd names it, Mount::Path() of its file.
        for (const Mount& mount : List()) {
            if (mount.graph == path) {
                return mount;
            }
        }

        return std::nullopt;
    }

    std::string Registry::Unescape(const std::string& field) {
        std::string text;
        for (size_t i = 0; i < field.size(); ++i) {
            if (field[i] == '\\' && i + 3 < field.size() && std::isdigit(field[i + 1]) &&
                std::isdigit(field[i + 2]) && std::isdigit(field[i + 3])) {
                text += static_cast<char>(
                    (field[i + 1] - '0') * 64 + (field[i + 2] - '0') * 8 + (field[i + 3] - '0')
                );
                i += 3;
            } else {
                text += field[i];
            }
        }

        return text;
    }

}
