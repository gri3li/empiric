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
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/node_file.h"
#include "cmd/empiric/inner/client/reader.h"
#include "cmd/empiric/inner/client/writer.h"
#include "inner/definition/function_checker.h"
#include "inner/definition/function_editor.h"
#include "inner/definition/text_formatter.h"
#include "inner/op/registry.h"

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

        // What it takes must outlive it.
        Maker(
            const Reader& reader,
            const Writer& writer,
            const Editor& editor,
            const ScopeExtractor& scopes,
            const LoopExtractor& loops,
            const inner::client::Locator& locator,
            const inner::client::Reader& mount_reader,
            const inner::client::Writer& mount_writer,
            const ::empiric::inner::definition::TextFormatter& text_formatter,
            const ::empiric::inner::definition::FunctionEditor& function_editor,
            const ::empiric::inner::definition::FunctionChecker& function_checker,
            const ::empiric::inner::op::Registry& registry
        )
            : reader_(reader)
            , writer_(writer)
            , editor_(editor)
            , scopes_(scopes)
            , loops_(loops)
            , locator_(locator)
            , mount_reader_(mount_reader)
            , mount_writer_(mount_writer)
            , text_formatter_(text_formatter)
            , function_editor_(function_editor)
            , function_checker_(function_checker)
            , registry_(registry) {}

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
        const inner::client::Locator& locator_;
        const inner::client::Reader& mount_reader_;
        const inner::client::Writer& mount_writer_;
        const ::empiric::inner::definition::TextFormatter& text_formatter_;
        const ::empiric::inner::definition::FunctionEditor& function_editor_;
        const ::empiric::inner::definition::FunctionChecker& function_checker_;
        const ::empiric::inner::op::Registry& registry_;
    };

}
