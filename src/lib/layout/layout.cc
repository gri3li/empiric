#include "layout/layout.h"

#include <vector>

namespace tfvfs::layout {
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

bool EndsWithExtension(const std::string& file) {
    return file.size() > kExtension.size() &&
           file.compare(file.size() - kExtension.size(), kExtension.size(), kExtension) == 0;
}

std::string WithoutExtension(const std::string& file) {
    return file.substr(0, file.size() - kExtension.size());
}

// A scope or a node of an area: parts[from], ... is its path there.
Location InArea(const std::string& function, std::vector<std::string> parts, size_t from) {
    if (parts.size() > from && IsNodeFile(parts.back())) {
        parts.back() = WithoutExtension(parts.back());
        return {Kind::kNode, function, Join(parts, from)};
    }
    return {Kind::kScope, function, Join(parts, from)};
}

} // namespace

const char kKeep[] = ".keep";

std::optional<Location> Parse(const std::string& path) {
    const std::vector<std::string> parts = Split(path);
    if (parts.empty()) {
        return Location{Kind::kRoot, "", ""};
    }
    if (parts[0] == "graph.pbtxt" && parts.size() == 1) {
        return Location{Kind::kGraph, "", ""};
    }
    if (parts[0] == "nodes") {
        return InArea("", parts, 1);
    }
    if (parts[0] != "functions") {
        return std::nullopt;
    }
    if (parts.size() == 1) {
        return Location{Kind::kFunctions, "", ""};
    }
    const std::string& function = parts[1];
    if (parts.size() == 2 && IsNodeFile(function)) {
        return Location{Kind::kFunction, WithoutExtension(function), ""};
    }
    // The directory of a body is named as its function, never as a file.
    if (function[0] == '.' || EndsWithExtension(function)) {
        return std::nullopt;
    }
    return InArea(function, parts, 2);
}

std::string NodePath(const std::string& function, const std::string& name) {
    return (function.empty() ? "nodes/" : "functions/" + function + "/") + NodeFile(name);
}

std::string NodeFile(const std::string& last) {
    return last + kExtension;
}

bool IsNodeFile(const std::string& file) {
    return EndsWithExtension(file);
}

} // namespace tfvfs::layout
