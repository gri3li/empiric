// The signature and the ret of a function changed and the rest, its body too,
// kept, as empiric fn ch does, checked as empiricd checks it: a refused change
// writes nothing.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/handlers/fn/inner/editor.h"
#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "cmd/empiric/handlers/fn/inner/writer.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/node_file.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/definition/function_editor.h"

namespace empiric::cmd::empiric::handlers::fn {

    class Changer {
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

        // What it takes must outlive it.
        Changer(
            const Reader& reader,
            const Writer& writer,
            const Editor& editor,
            const inner::client::Locator& locator,
            const inner::client::Reader& mount_reader,
            const ::empiric::inner::definition::FunctionEditor& function_editor
        )
            : reader_(reader)
            , writer_(writer)
            , editor_(editor)
            , locator_(locator)
            , mount_reader_(mount_reader)
            , function_editor_(function_editor) {}

        // Changes the function `name`, its name in the mount of the current
        // directory or its path, library/<f>. Throws CLI::ValidationError for a
        // change the function cannot take, and std::runtime_error for a function
        // that is not there or is refused.
        void Change(const std::string& name, const Settings& settings) const;

      private:
        // Removes the argument `name` of `args`; CLI::ValidationError of `option` if
        // there is none.
        template <class Args>
        static void RemoveArg(Args& args, const std::string& option, const std::string& name);

        const Reader& reader_;
        const Writer& writer_;
        const Editor& editor_;
        const inner::client::Locator& locator_;
        const inner::client::Reader& mount_reader_;
        const ::empiric::inner::definition::FunctionEditor& function_editor_;
    };

}
