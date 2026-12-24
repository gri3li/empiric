// A function renamed, as empiric fn mv does: its directory, as mv does, and
// what calls it follows: the op of a node, a function in an attribute, a
// gradient.

#pragma once

#include <string>

#include "cmd/empiric/handlers/fn/inner/editor.h"
#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/node_file.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/definition/function_editor.h"
#include "inner/op/registry.h"

namespace empiric::cmd::empiric::handlers::fn {

    class Renamer {
      public:
        // What it takes must outlive it.
        Renamer(
            const Reader& reader,
            const Editor& editor,
            const inner::client::Locator& locator,
            const inner::client::Reader& mount_reader,
            const ::empiric::inner::definition::FunctionEditor& function_editor,
            const ::empiric::inner::op::Registry& registry
        )
            : reader_(reader)
            , editor_(editor)
            , locator_(locator)
            , mount_reader_(mount_reader)
            , function_editor_(function_editor)
            , registry_(registry) {}

        // Renames the function `name`, its name in the mount of the current
        // directory or its path, library/<f>, to `to`. Throws std::runtime_error
        // when it is not there, `to` is taken by a function or by an op of
        // TensorFlow, or the graph with the change is refused.
        void Rename(const std::string& name, const std::string& to) const;

      private:
        const Reader& reader_;
        const Editor& editor_;
        const inner::client::Locator& locator_;
        const inner::client::Reader& mount_reader_;
        const ::empiric::inner::definition::FunctionEditor& function_editor_;
        const ::empiric::inner::op::Registry& registry_;
    };

}
