// Fields of a node file changed and the rest left, as empiric node ch does,
// checked as a new node is.

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/editor.h"
#include "cmd/empiric/handlers/node/inner/reader.h"
#include "cmd/empiric/handlers/node/inner/writer.h"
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

    // `reader`, `editor` and `writer` must outlive the changer.
    Changer(const Reader& reader, const Editor& editor, const Writer& writer)
        : reader_(reader)
        , editor_(editor)
        , writer_(writer) {}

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
};

} // namespace empiric::cmd::empiric::handlers::node
