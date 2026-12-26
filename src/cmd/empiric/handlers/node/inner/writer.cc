#include "cmd/empiric/handlers/node/inner/writer.h"

#include <ranges>
#include <stdexcept>
#include <system_error>

#include "cmd/empiric/handlers/node/inner/put_checker.h"
#include "inner/definition/text_formatter.h"
#include "inner/layout/location.h"

namespace empiric::cmd::empiric::handlers::node {

    std::string Writer::Text(
        const inner::client::NodeFile& located,
        const tensorflow::GraphDef& graph,
        const tensorflow::NodeDef& node,
        bool dry_run
    ) const {
        const std::string& function = located.location.function;
        const PutChecker::Checked checked = put_checker_.Check(graph, node, function);
        if (!checked.broken.empty()) {
            if (!dry_run) {
                throw std::runtime_error(checked.broken);
            }
            logger_.Note(checked.broken);
        }
        const std::string text = text_formatter_.Node(checked.node);

        return function.empty()
            ? ::empiric::inner::layout::Location::kShebang + std::string("\n") + text
            : text;
    }

    void Writer::Write(
        const std::filesystem::path& path,
        const std::string& text,
        bool create
    ) const {
        try {
            mount_writer_.Write(path, text, create);
        } catch (const std::runtime_error& error) {
            // Checked, yet refused: the graph changed in between.
            throw std::runtime_error(
                std::string(error.what()) +
                "; the graph changed after the check, see the log of empiricd (empiric mount show)"
            );
        }
    }

    std::vector<std::filesystem::path> Writer::MissingScopes(
        const std::filesystem::path& path
    ) const {
        std::vector<std::filesystem::path> missing;
        for (std::filesystem::path dir = path.parent_path(); !std::filesystem::is_directory(dir);
             dir = dir.parent_path()) {
            missing.push_back(dir);
        }

        return missing;
    }

    void Writer::WriteInScopes(
        const std::vector<std::filesystem::path>& scopes,
        const std::filesystem::path& path,
        const std::string& text
    ) const {
        namespace fs = std::filesystem;
        std::vector<fs::path> made;
        try {
            for (const fs::path& dir : std::views::reverse(scopes)) {
                fs::create_directory(dir);
                made.push_back(dir);
            }
            Write(path, text, true);
        } catch (...) {
            for (const fs::path& dir : std::views::reverse(made)) {
                std::error_code ignored;
                fs::remove(dir, ignored);
            }
            throw;
        }
    }

}
