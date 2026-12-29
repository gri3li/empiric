#include "inner/layout/location.h"

#include <string_view>

namespace empiric::inner::layout {

    std::optional<Location> Location::Parse(const std::string& path) {
        const std::vector<std::string> parts = Split(path);
        if (parts.empty()) {
            return Location{.kind = Kind::kRoot};
        }
        if (parts[0] == kInfo) {
            if (parts.size() == 1) {
                return Location{.kind = Kind::kInfo};
            }
            if (parts.size() == 2 && parts[1] == "server") {
                return Location{.kind = Kind::kServer};
            }
            if (parts.size() == 2 && parts[1] == kSnapshot) {
                return Location{.kind = Kind::kSnapshot};
            }
            if (parts.size() == 2 && parts[1] == "logdir") {
                return Location{.kind = Kind::kLogdir};
            }
            if (parts[1] != kOpsDir || parts.size() > 4) {
                return std::nullopt;
            }
            if (parts.size() == 2) {
                return Location{.kind = Kind::kOps};
            }
            if (parts.size() == 3) {
                return Location{.kind = Kind::kOpLibrary, .library = parts[2]};
            }
            if (parts[3] == kLibraryPath) {
                return Location{.kind = Kind::kOpLibraryPath, .library = parts[2]};
            }

            return Location{.kind = Kind::kOp, .name = parts[3], .library = parts[2]};
        }
        if (parts[0] == "nodes") {
            return InArea("", parts, 1);
        }
        // A resource has no extension: only the declarations tell it from a scope.
        if (parts[0] == "resources") {
            return Location{.kind = Kind::kResources, .name = Join(parts, 1)};
        }
        if (parts[0] != "library") {
            return std::nullopt;
        }
        if (parts.size() == 1) {
            return Location{.kind = Kind::kLibrary};
        }
        // A function is a directory, as the graph: its file and its nodes. A
        // hidden name is not one: it is left for what the library has besides.
        const std::string& function = parts[1];
        if (function.starts_with('.')) {
            return std::nullopt;
        }
        if (parts.size() == 2) {
            return Location{.kind = Kind::kFunctionDir, .function = function};
        }
        if (parts[2] == kFunctionFile && parts.size() == 3) {
            return Location{.kind = Kind::kFunction, .function = function};
        }
        if (parts[2] == "nodes") {
            return InArea(function, parts, 3);
        }
        if (parts.size() == 3) {
            return Location{.kind = Kind::kFunctionDraft, .function = function, .name = parts[2]};
        }

        return std::nullopt;
    }

    std::string Location::NodePath(const std::string& function, const std::string& name) {
        return AreaPath(function) + "/" + NodeFile(name);
    }

    std::string Location::FunctionPath(const std::string& function) {
        return "library/" + function;
    }

    std::string Location::AreaPath(const std::string& function) {
        return function.empty() ? "nodes" : FunctionPath(function) + "/nodes";
    }

    std::string Location::NodeFile(const std::string& last) {
        return last + kExtension;
    }

    bool Location::IsNodeFile(const std::string& file) {
        // A name, then the extension: ".pbtxt" alone is not one.
        return file.size() > std::string_view(kExtension).size() && file.ends_with(kExtension);
    }

    std::vector<std::string> Location::Split(const std::string& path) {
        std::vector<std::string> parts;
        size_t begin = 0;
        while (begin < path.size()) {
            size_t end = path.find('/', begin);
            if (end == std::string::npos) {
                end = path.size();
            }
            if (end > begin) {
                parts.push_back(path.substr(begin, end - begin));
            }
            begin = end + 1;
        }

        return parts;
    }

    std::string Location::Join(const std::vector<std::string>& parts, size_t from) {
        std::string text;
        for (size_t i = from; i < parts.size(); ++i) {
            text += (i > from ? "/" : "") + parts[i];
        }

        return text;
    }

    Location Location::InArea(
        const std::string& function,
        std::vector<std::string> parts,
        size_t from
    ) {
        if (parts.size() > from && IsNodeFile(parts.back())) {
            parts.back().resize(parts.back().size() - std::string_view(kExtension).size());

            return {.kind = Kind::kNode, .function = function, .name = Join(parts, from)};
        }

        return {.kind = Kind::kScope, .function = function, .name = Join(parts, from)};
    }

}
