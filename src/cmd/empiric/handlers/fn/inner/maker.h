// A new function made, as empiric fn mk does: of the arguments and outputs
// given, with an empty body, or of a part of the graph, which then calls it.
// Checked as empiricd checks it before anything is written.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/handlers/fn/inner/editor.h"
#include "cmd/empiric/handlers/fn/inner/loop_extractor.h"
#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "cmd/empiric/handlers/fn/inner/scope_extractor.h"
#include "cmd/empiric/handlers/fn/inner/writer.h"

namespace empiric::cmd::empiric::handlers::fn {

class Maker {
public:
    // What the function is made of.
    struct Settings {
        std::vector<std::string> inputs{}; // name:type
        std::vector<std::string> outputs{}; // name:type
        std::vector<std::string> ret{}; // output=input
        std::string from{}; // a scope to make it of, "" for none
        std::string from_loop{}; // a scope with a loop, "" for none
        std::string cond{}; // the function of its condition
        std::string call{}; // the node that calls it
        bool dry_run = false; // print, make nothing
    };

    // The dependencies must outlive the maker.
    Maker(
        const Reader& reader,
        const Writer& writer,
        const Editor& editor,
        const ScopeExtractor& scopes,
        const LoopExtractor& loops
    )
        : reader_(reader)
        , writer_(writer)
        , editor_(editor)
        , scopes_(scopes)
        , loops_(loops) {}

    // Makes the function `name`, its name in the mount of the current
    // directory or its path, library/<f>. Throws CLI::ValidationError for
    // settings that do not go together, and std::runtime_error for a function
    // that cannot be made or is refused.
    void Make(const std::string& name, const Settings& settings) const;

private:
    const Reader& reader_;
    const Writer& writer_;
    const Editor& editor_;
    const ScopeExtractor& scopes_;
    const LoopExtractor& loops_;
};

} // namespace empiric::cmd::empiric::handlers::fn
