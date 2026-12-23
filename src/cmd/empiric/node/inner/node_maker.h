// A new node file made from its op, inputs and attributes, as empiric node mk
// does.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/node/inner/node_editor.h"
#include "cmd/empiric/node/inner/node_reader.h"
#include "cmd/empiric/node/inner/node_writer.h"

namespace empiric {

class NodeMaker {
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

    // `reader`, `editor` and `writer` must outlive the maker.
    NodeMaker(const NodeReader& reader, const NodeEditor& editor, const NodeWriter& writer)
        : reader_(reader)
        , editor_(editor)
        , writer_(writer) {}

    // Makes the node file `file`. A note on stderr tells an int32 guessed from
    // a value. Throws CLI::ValidationError for a bad attribute, and
    // std::runtime_error for a node that cannot be made or is refused.
    void Make(const std::string& file, const Settings& settings) const;

private:
    const NodeReader& reader_;
    const NodeEditor& editor_;
    const NodeWriter& writer_;
};

} // namespace empiric
