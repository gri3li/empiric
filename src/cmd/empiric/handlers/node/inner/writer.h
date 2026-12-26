// Node files written to a mount: the node checked against one version of
// graph.pbtxt, then written as cp would.

#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/put_checker.h"
#include "cmd/empiric/inner/client/node_file.h"
#include "cmd/empiric/inner/client/writer.h"
#include "inner/definition/text_formatter.h"
#include "inner/log/logger.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    class Writer {
      public:
        // What it takes must outlive it.
        Writer(
            const inner::client::Writer& mount_writer,
            const ::empiric::inner::definition::TextFormatter& text_formatter,
            const PutChecker& put_checker,
            const ::empiric::inner::log::Logger& logger
        )
            : mount_writer_(mount_writer)
            , text_formatter_(text_formatter)
            , put_checker_(put_checker)
            , logger_(logger) {}

        // The text of `node` checked against `graph`: as TensorFlow completes it,
        // as the file reads after (tree/), so --dry-run prints what cat will: with
        // the shebang and an empty line in nodes/, as it is in a body. Throws for a
        // node that is wrong in itself. What does not fit between it and other nodes
        // is a note of `dry_run`; empiricd refuses such a node, so without it that
        // throws too.
        std::string Text(
            const inner::client::NodeFile& located,
            const tensorflow::GraphDef& graph,
            const tensorflow::NodeDef& node,
            bool dry_run
        ) const;

        // Writes the checked `text` to `path`, a new file when `create`.
        void Write(const std::filesystem::path& path, const std::string& text, bool create) const;

        // The directories above `path` that are not there, the deepest first, up
        // to nodes/ of the graph or of a body, which has to be there.
        std::vector<std::filesystem::path> MissingScopes(const std::filesystem::path& path) const;

        // Makes `scopes`, as MissingScopes() gives them, and writes `text` to the
        // new file `path`. empiricd removes the NoOps .keep that mkdir made in
        // them: the node keeps the scopes. If the write fails, the scopes go again.
        void WriteInScopes(
            const std::vector<std::filesystem::path>& scopes,
            const std::filesystem::path& path,
            const std::string& text
        ) const;

      private:
        const inner::client::Writer& mount_writer_;
        const ::empiric::inner::definition::TextFormatter& text_formatter_;
        const PutChecker& put_checker_;
        const ::empiric::inner::log::Logger& logger_;
    };

}
