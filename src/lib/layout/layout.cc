#include "layout/layout.h"

#include <string>
#include <string_view>
#include <vector>

namespace empiric::layout {
namespace {

const std::string kExtension = ".pbtxt";

std::vector<std::string> Split(const std::string& path) {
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

// parts[from], ..., with slashes between.
std::string Join(const std::vector<std::string>& parts, size_t from) {
    std::string text;
    for (size_t i = from; i < parts.size(); ++i) {
        text += (i > from ? "/" : "") + parts[i];
    }
    return text;
}

// A name, then the extension: ".pbtxt" alone is not one.
bool EndsWithExtension(const std::string& file) {
    return file.size() > kExtension.size() && file.ends_with(kExtension);
}

std::string WithoutExtension(const std::string& file) {
    return file.substr(0, file.size() - kExtension.size());
}

// A scope or a node of an area: parts[from], ... is its path there.
Location InArea(const std::string& function, std::vector<std::string> parts, size_t from) {
    if (parts.size() > from && IsNodeFile(parts.back())) {
        parts.back() = WithoutExtension(parts.back());
        return {.kind = Kind::kNode, .function = function, .name = Join(parts, from)};
    }
    return {.kind = Kind::kScope, .function = function, .name = Join(parts, from)};
}

} // namespace

const char kInfo[] = ".empiric";
const char kKeep[] = ".keep";
const char kTemporary[] = "tmp";

bool IsTemporary(const std::string& name) {
    const std::string_view scope = kTemporary;
    return name.starts_with(scope) && (name.size() == scope.size() || name[scope.size()] == '/');
}

const char kShebang[] = "#!/usr/bin/env -S empiric node run\n";

std::optional<Location> Parse(const std::string& path) {
    const std::vector<std::string> parts = Split(path);
    if (parts.empty()) {
        return Location{.kind = Kind::kRoot};
    }
    if (parts[0] == "graph.pbtxt" && parts.size() == 1) {
        return Location{.kind = Kind::kGraph};
    }
    if (parts[0] == kInfo) {
        if (parts.size() == 1) {
            return Location{.kind = Kind::kInfo};
        }
        if (parts.size() == 2 && parts[1] == "server") {
            return Location{.kind = Kind::kServer};
        }
        if (parts.size() == 2 && parts[1] == "logdir") {
            return Location{.kind = Kind::kLogdir};
        }
        return std::nullopt;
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
    return std::nullopt;
}

const char kFunctionFile[] = "function.pbtxt";

std::string FunctionPath(const std::string& function) {
    return "library/" + function;
}

std::string AreaPath(const std::string& function) {
    return function.empty() ? "nodes" : FunctionPath(function) + "/nodes";
}

std::string NodePath(const std::string& function, const std::string& name) {
    return AreaPath(function) + "/" + NodeFile(name);
}

std::string NodeFile(const std::string& last) {
    return last + kExtension;
}

bool IsNodeFile(const std::string& file) {
    return EndsWithExtension(file);
}

} // namespace empiric::layout
