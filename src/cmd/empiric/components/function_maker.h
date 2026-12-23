// A new function made, as empiric fn mk does: of the arguments and outputs
// given, with an empty body, or of a part of the graph, which then calls it.
// Checked as empiricd checks it before anything is written.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/components/function_editor.h"
#include "cmd/empiric/components/function_loop_extractor.h"
#include "cmd/empiric/components/function_reader.h"
#include "cmd/empiric/components/function_scope_extractor.h"
#include "cmd/empiric/components/function_writer.h"

namespace empiric {

class FunctionMaker {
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
    FunctionMaker(
        const FunctionReader& reader,
        const FunctionWriter& writer,
        const FunctionEditor& editor,
        const FunctionScopeExtractor& scopes,
        const FunctionLoopExtractor& loops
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
    const FunctionReader& reader_;
    const FunctionWriter& writer_;
    const FunctionEditor& editor_;
    const FunctionScopeExtractor& scopes_;
    const FunctionLoopExtractor& loops_;
};

} // namespace empiric
