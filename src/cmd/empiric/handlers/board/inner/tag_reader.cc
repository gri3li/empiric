#include "cmd/empiric/handlers/board/inner/tag_reader.h"

#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace empiric::cmd::empiric::handlers::board {

    std::vector<::empiric::inner::events::Tag> TagReader::Read(
        const std::string& name,
        const Filter& filter
    ) const {
        namespace fs = std::filesystem;
        const std::string logdir = graphs_.Logdir(name);
        std::error_code error;
        if (!fs::is_directory(logdir, error)) {
            throw std::runtime_error(
                logdir + ": no events; empiricd and the summary ops write them"
            );
        }
        const auto kept = [&](const std::vector<std::string>& wanted, const std::string& value) {
            return wanted.empty() || std::find(wanted.begin(), wanted.end(), value) != wanted.end();
        };
        std::vector<::empiric::inner::events::Tag> shown;
        for (::empiric::inner::events::Tag& tag : events_.Read(logdir)) {
            if (kept(filter.runs, tag.run) && kept(filter.tags, tag.tag)) {
                shown.push_back(std::move(tag));
            }
        }
        if (shown.empty() && (!filter.runs.empty() || !filter.tags.empty())) {
            throw std::runtime_error(
                logdir + ": no tag of --run and --tag; empiric board inspect " + name +
                " lists them"
            );
        }

        return shown;
    }

}
