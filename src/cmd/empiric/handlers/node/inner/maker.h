// A new node file made from its op, inputs and attributes, as empiric node mk
// does.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/editor.h"
#include "cmd/empiric/handlers/node/inner/reader.h"
#include "cmd/empiric/handlers/node/inner/writer.h"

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

    // `reader`, `editor` and `writer` must outlive the maker.
    Maker(const Reader& reader, const Editor& editor, const Writer& writer)
        : reader_(reader)
        , editor_(editor)
        , writer_(writer) {}

    // Makes the node file `file`. A note on stderr tells an int32 guessed from
    // a value. Throws CLI::ValidationError for a bad attribute, and
    // std::runtime_error for a node that cannot be made or is refused.
    void Make(const std::string& file, const Settings& settings) const;

private:
    const Reader& reader_;
    const Editor& editor_;
    const Writer& writer_;
};

} // namespace empiric::cmd::empiric::handlers::node
