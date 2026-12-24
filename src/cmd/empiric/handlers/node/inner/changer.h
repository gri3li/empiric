// Fields of a node file changed and the rest left, as empiric node ch does,
// checked as a new node is.

#pragma once

#include <optional>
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
#include "inner/definition/text_parser.h"
#include "tensorflow/core/framework/node_def.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    class Changer {
      public:
        // What changes. The indexes of an input, 0 the first, are those the node
        // has before the change.
        struct Settings {
            std::vector<std::string> replaced{}; // inputs, n=input
            std::vector<std::string> added{}; // inputs, at the end
            std::vector<std::string> removed{}; // indexes of inputs
            std::vector<std::string> attrs{}; // name=value
            std::vector<std::string> dropped{}; // names of attributes
            std::optional<std::string> device{}; // "" for none
            std::vector<std::string> comment{}; // its lines, none to keep it
            bool uncomment = false; // remove the comment
            bool dry_run = false; // print the text, write nothing
        };

        // What it takes must outlive it.
        Changer(
            const Reader& reader,
            const Editor& editor,
            const Writer& writer,
            const inner::attr::OpDefReader& op_defs,
            const inner::attr::Editor& attrs,
            const inner::attr::BodyBuilder& bodies,
            const inner::client::Locator& locator,
            const inner::client::Reader& mount_reader,
            const ::empiric::inner::definition::TextParser& text_parser
        )
            : reader_(reader)
            , editor_(editor)
            , writer_(writer)
            , op_defs_(op_defs)
            , attrs_(attrs)
            , bodies_(bodies)
            , locator_(locator)
            , mount_reader_(mount_reader)
            , text_parser_(text_parser) {}

        // Changes the node file `file`. Throws CLI::ValidationError for a change
        // the node cannot take, and std::runtime_error for a node that is not
        // there or is refused.
        void Change(const std::string& file, const Settings& settings) const;

      private:
        // The inputs and attributes of `node` changed: the inputs replaced by the
        // indexes they had, then removed, then added; the attributes after. A
        // change of the inputs drops the attributes TensorFlow infers from them,
        // such as T, unless `settings.attrs` gives them.
        void ChangeFields(
            tensorflow::NodeDef& node,
            const tensorflow::OpDef& def,
            const Settings& settings
        ) const;

        // An index of an input of `node`, of the option `option`.
        int InputIndex(
            const std::string& option,
            const std::string& text,
            const tensorflow::NodeDef& node
        ) const;

        const Reader& reader_;
        const Editor& editor_;
        const Writer& writer_;
        const inner::attr::OpDefReader& op_defs_;
        const inner::attr::Editor& attrs_;
        const inner::attr::BodyBuilder& bodies_;
        const inner::client::Locator& locator_;
        const inner::client::Reader& mount_reader_;
        const ::empiric::inner::definition::TextParser& text_parser_;
    };

}
