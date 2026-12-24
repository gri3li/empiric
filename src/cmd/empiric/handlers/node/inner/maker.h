// A new node file made from its op, inputs and attributes, as empiric node mk
// does.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/editor.h"
#include "cmd/empiric/handlers/node/inner/reader.h"
#include "cmd/empiric/handlers/node/inner/writer.h"
#include "cmd/empiric/inner/attr/body_builder.h"
#include "cmd/empiric/inner/attr/editor.h"
#include "cmd/empiric/inner/attr/op_def_reader.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/node_file.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/log/logger.h"

namespace empiric::cmd::empiric::handlers::node {

    class Maker {
      public:
        // What the node is made of.
        struct Settings {
            std::string op;
            std::vector<std::string> inputs{};
            std::vector<std::string> attrs{}; // name=value
            std::string device{};
            std::vector<std::string> comment{}; // its lines
            bool dry_run = false; // print the text, write nothing
            bool mkdir = false; // make the scopes that are missing
        };

        // What it takes must outlive it.
        Maker(
            const Reader& reader,
            const Editor& editor,
            const Writer& writer,
            const inner::attr::OpDefReader& op_defs,
            const inner::attr::Editor& attrs,
            const inner::attr::BodyBuilder& bodies,
            const inner::client::Locator& locator,
            const inner::client::Reader& mount_reader,
            const ::empiric::inner::log::Logger& logger
        )
            : reader_(reader)
            , editor_(editor)
            , writer_(writer)
            , op_defs_(op_defs)
            , attrs_(attrs)
            , bodies_(bodies)
            , locator_(locator)
            , mount_reader_(mount_reader)
            , logger_(logger) {}

        // Makes the node file `file`. A note on stderr tells an int32 guessed from
        // a value. Throws CLI::ValidationError for a bad attribute, and
        // std::runtime_error for a node that cannot be made or is refused.
        void Make(const std::string& file, const Settings& settings) const;

      private:
        const Reader& reader_;
        const Editor& editor_;
        const Writer& writer_;
        const inner::attr::OpDefReader& op_defs_;
        const inner::attr::Editor& attrs_;
        const inner::attr::BodyBuilder& bodies_;
        const inner::client::Locator& locator_;
        const inner::client::Reader& mount_reader_;
        const ::empiric::inner::log::Logger& logger_;
    };

}
