#include "client/client.h"

#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <system_error>

#include "google/protobuf/text_format.h"

namespace empiric::client {
namespace {

namespace fs = std::filesystem;

bool IsRoot(const fs::path& dir) {
    std::error_code error;
    return fs::is_regular_file(dir / "graph.pbtxt", error) &&
        fs::is_directory(dir / "nodes", error);
}

} // namespace

NodeFile Locate(const fs::path& file) {
    const fs::path absolute = fs::absolute(file).lexically_normal();
    for (fs::path dir = absolute.parent_path(); dir != dir.parent_path(); dir = dir.parent_path()) {
        if (IsRoot(dir)) {
            const std::optional<layout::Location> location =
                layout::Parse(absolute.lexically_relative(dir).generic_string());
            if (!location || location->kind != layout::Kind::kNode) {
                break;
            }
            return {dir, *location};
        }
    }
    throw std::runtime_error(file.string() + ": not a node of a mount of empiricd");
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

std::string Server(const fs::path& root) {
    std::string text = ReadFile(root, "server");
    while (!text.empty() && (text.back() == '\n' || text.back() == ' ')) {
        text.pop_back();
    }
    return text;
}

tensorflow::GraphDef ReadGraph(const fs::path& root) {
    tensorflow::GraphDef def;
    if (!google::protobuf::TextFormat::ParseFromString(ReadFile(root, "graph.pbtxt"), &def)) {
        throw std::runtime_error((root / "graph.pbtxt").string() + ": not a GraphDef");
    }
    return def;
}

std::string Display(const fs::path& path, bool relative) {
    return relative ? path.lexically_relative(fs::current_path()).string() : path.string();
}

} // namespace empiric::client
