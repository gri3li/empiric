#include "client/client.h"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <initializer_list>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <unistd.h>

#include "definition/text.h"

namespace empiric::client {
namespace {

namespace fs = std::filesystem;

// Whether `dir` is the root of a mount: it has .empiric/, as a work tree of
// git has .git/. A directory with graph.pbtxt and nodes/ may be a copy, or a
// project of its own.
bool IsRoot(const fs::path& dir) {
    std::error_code error;
    return fs::is_directory(dir / layout::kInfo, error);
}

} // namespace

namespace {

// The root of the mount above `path` and the location of `path` there, if it
// is of a kind of `kinds`.
std::optional<NodeFile> Find(const fs::path& path, std::initializer_list<layout::Kind> kinds) {
    fs::path absolute = fs::absolute(path).lexically_normal();
    if (!absolute.has_filename()) {
        absolute = absolute.parent_path(); // nodes/ as nodes
    }
    for (fs::path dir = absolute.parent_path(); dir != dir.parent_path(); dir = dir.parent_path()) {
        if (IsRoot(dir)) {
            const std::optional<layout::Location> location =
                layout::Parse(absolute.lexically_relative(dir).generic_string());
            if (!location || std::find(kinds.begin(), kinds.end(), location->kind) == kinds.end()) {
                return std::nullopt;
            }
            return NodeFile{dir, *location};
        }
    }
    return std::nullopt;
}

} // namespace

NodeFile LocateFunction(const std::string& function) {
    if (function.find('/') != std::string::npos) {
        if (const std::optional<NodeFile> found =
                Find(function, {layout::Kind::kFunctionDir, layout::Kind::kFunction})) {
            return {
                found->root,
                {.kind = layout::Kind::kFunctionDir, .function = found->location.function}
            };
        }
        throw std::runtime_error(function + ": not a function of library/ of a mount of empiricd");
    }
    const fs::path here = fs::current_path();
    for (fs::path dir = here;; dir = dir.parent_path()) {
        if (IsRoot(dir)) {
            return {dir, {.kind = layout::Kind::kFunctionDir, .function = function}};
        }
        if (dir == dir.parent_path()) {
            break;
        }
    }
    throw std::runtime_error(
        here.string() + ": not in a mount of empiricd; name the function by its path, library/" +
        function
    );
}

NodeFile Locate(const fs::path& file) {
    if (const std::optional<NodeFile> node = Find(file, {layout::Kind::kNode})) {
        return *node;
    }
    throw std::runtime_error(file.string() + ": not a node of a mount of empiricd");
}

NodeFile LocateNodes(const fs::path& path) {
    if (const std::optional<NodeFile> node =
            Find(path, {layout::Kind::kNode, layout::Kind::kScope})) {
        return *node;
    }
    throw std::runtime_error(
        path.string() + ": not a node or a directory of nodes of a mount of empiricd"
    );
}

std::string ReadFile(const fs::path& root, const std::string& name) {
    const fs::path path = root / name;
    const std::ifstream in(path);
    std::stringstream text;
    text << in.rdbuf();
    if (!in) {
        throw std::runtime_error(path.string() + ": cannot read it");
    }
    return text.str();
}

namespace {

// The value of the file `name` of .empiric/: its text without the line break.
std::string InfoOf(const fs::path& root, const std::string& name) {
    std::string text = ReadFile(root / layout::kInfo, name);
    while (!text.empty() && (text.back() == '\n' || text.back() == ' ')) {
        text.pop_back();
    }
    return text;
}

} // namespace

std::string Server(const fs::path& root) {
    return InfoOf(root, "server");
}

std::string Logdir(const fs::path& root) {
    return InfoOf(root, "logdir");
}

tensorflow::GraphDef ReadGraph(const fs::path& root) {
    try {
        return definition::ParseGraph(ReadFile(root, "graph.pbtxt"));
    } catch (const std::invalid_argument& error) {
        throw std::runtime_error(
            (root / "graph.pbtxt").string() + ": not a GraphDef: " + error.what()
        );
    }
}

std::string Display(const fs::path& path, bool relative) {
    return relative ? path.lexically_relative(fs::current_path()).string() : path.string();
}

void WriteNode(const fs::path& path, const std::string& text, bool create) {
    const int flags = O_WRONLY | (create ? O_CREAT | O_EXCL : O_TRUNC);
    const int fd = ::open(path.c_str(), flags, 0644);
    if (fd < 0) {
        throw std::runtime_error(path.string() + ": " + std::strerror(errno));
    }
    const char* data = text.data();
    size_t left = text.size();
    int error = 0;
    while (left > 0) {
        const ssize_t n = ::write(fd, data, left);
        if (n < 0) {
            error = errno;
            break;
        }
        data += n;
        left -= static_cast<size_t>(n);
    }
    if (::close(fd) != 0 && error == 0) {
        error = errno;
    }
    if (error != 0) {
        throw std::runtime_error(path.string() + ": " + std::strerror(error));
    }
}

} // namespace empiric::client
