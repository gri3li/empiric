// The signature and the ret of a function changed and the rest, its body too,
// kept, as empiric fn ch does, checked as empiricd checks it: a refused change
// writes nothing.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/components/function_editor.h"
#include "cmd/empiric/components/function_reader.h"
#include "cmd/empiric/components/function_writer.h"

namespace empiric {

class FunctionChanger {
public:
    // What changes: removed first, then added at the end; an output removed
    // takes its ret with it.
    struct Settings {
        std::vector<std::string> inputs{}; // added, name:type
        std::vector<std::string> removed_inputs{}; // names
        std::vector<std::string> outputs{}; // added, name:type
        std::vector<std::string> removed_outputs{}; // names
        std::vector<std::string> ret{}; // output=input
        bool dry_run = false; // print the file, write nothing
    };

    // The dependencies must outlive the changer.
    FunctionChanger(
        const FunctionReader& reader,
        const FunctionWriter& writer,
        const FunctionEditor& editor
    )
        : reader_(reader)
        , writer_(writer)
        , editor_(editor) {}

    // Changes the function `name`, its name in the mount of the current
    // directory or its path, library/<f>. Throws CLI::ValidationError for a
    // change the function cannot take, and std::runtime_error for a function
    // that is not there or is refused.
    void Change(const std::string& name, const Settings& settings) const;

private:
    const FunctionReader& reader_;
    const FunctionWriter& writer_;
    const FunctionEditor& editor_;
};

} // namespace empiric
