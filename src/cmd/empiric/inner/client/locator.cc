#include "cmd/empiric/inner/client/locator.h"

#include <algorithm>
#include <stdexcept>
#include <system_error>

namespace empiric::cmd::empiric::inner::client {

    NodeFile Locator::LocateFunction(const std::filesystem::path& path) const {
        const std::optional<NodeFile> found = Find(
            path,
            {::empiric::inner::layout::Kind::kFunctionDir,
             ::empiric::inner::layout::Kind::kFunction}
        );
        if (found) {
            return {
                found->root,
                {.kind = ::empiric::inner::layout::Kind::kFunctionDir,
                 .function = found->location.function}
            };
        }
        const std::string message = path.string() +
            ": not a function of library/ of a mount of empiricd";
        // A name alone, as an op or an attribute of a node has it.
        const std::filesystem::path here = std::filesystem::current_path();
        if (path.has_filename() && !path.has_parent_path()) {
            for (std::filesystem::path dir = here;; dir = dir.parent_path()) {
                if (IsRoot(dir)) {
                    const std::filesystem::path meant = dir /
                        ::empiric::inner::layout::Location::FunctionPath(path.string());
                    throw std::runtime_error(
                        message + "\nhint: " + meant.lexically_relative(here).string()
                    );
                }
                if (dir == dir.parent_path()) {
                    break;
                }
            }
        }
        throw std::runtime_error(message);
    }

    NodeFile Locator::Locate(const std::filesystem::path& file) const {
        if (const std::optional<NodeFile> node = Find(
                file,
                {::empiric::inner::layout::Kind::kNode}
            )) {
            return *node;
        }
        throw std::runtime_error(file.string() + ": not a node of a mount of empiricd");
    }

    std::filesystem::path Locator::LocateRoot(const std::filesystem::path& path) const {
        std::error_code error;
        if (!std::filesystem::exists(path, error)) {
            throw std::runtime_error(path.string() + ": no such file or directory");
        }
        std::filesystem::path absolute = std::filesystem::absolute(path).lexically_normal();
        if (!absolute.has_filename()) {
            absolute = absolute.parent_path(); // nodes/ as nodes
        }
        for (std::filesystem::path dir = absolute;; dir = dir.parent_path()) {
            if (IsRoot(dir)) {
                return dir;
            }
            if (dir == dir.parent_path()) {
                break;
            }
        }
        throw std::runtime_error(path.string() + ": not in a mount of empiricd");
    }

    NodeFile Locator::LocateNodes(const std::filesystem::path& path) const {
        const std::optional<NodeFile> node = Find(
            path,
            {::empiric::inner::layout::Kind::kNode, ::empiric::inner::layout::Kind::kScope}
        );
        if (node) {
            return *node;
        }
        throw std::runtime_error(
            path.string() + ": not a node or a directory of nodes of a mount of empiricd"
        );
    }

    bool Locator::IsRoot(const std::filesystem::path& dir) {
        std::error_code error;

        return std::filesystem::is_directory(
            dir / ::empiric::inner::layout::Location::kInfo,
            error
        );
    }

    std::optional<NodeFile> Locator::Find(
        const std::filesystem::path& path,
        std::initializer_list<::empiric::inner::layout::Kind> kinds
    ) {
        std::filesystem::path absolute = std::filesystem::absolute(path).lexically_normal();
        if (!absolute.has_filename()) {
            absolute = absolute.parent_path(); // nodes/ as nodes
        }
        for (std::filesystem::path dir = absolute.parent_path(); dir != dir.parent_path();
             dir = dir.parent_path()) {
            if (IsRoot(dir)) {
                const std::optional<::empiric::inner::layout::Location> location =
                    ::empiric::inner::layout::Location::Parse(
                        absolute.lexically_relative(dir).generic_string()
                    );
                if (!location ||
                    std::find(kinds.begin(), kinds.end(), location->kind) == kinds.end()) {
                    return std::nullopt;
                }

                return NodeFile{dir, *location};
            }
        }

        return std::nullopt;
    }

}
