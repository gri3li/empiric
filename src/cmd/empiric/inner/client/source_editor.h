// The graph file of a mount, changed whole, as git would change it: for a change
// of many nodes at once. empiricd reads the file anew, so the mount goes from
// the graph before to the graph after, with nothing in between.

#pragma once

#include <filesystem>
#include <functional>

#include "inner/mounts/registry.h"
#include "inner/source/loader.h"
#include "inner/source/saver.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::inner::client {

    class SourceEditor {
      public:
        using Edit = std::function<tensorflow::GraphDef(const tensorflow::GraphDef&)>;

        // What it takes must outlive it.
        SourceEditor(
            const ::empiric::inner::mounts::Registry& mounts,
            const ::empiric::inner::source::Loader& loader,
            const ::empiric::inner::source::Saver& saver
        )
            : mounts_(mounts)
            , loader_(loader)
            , saver_(saver) {}

        // Puts what `edit` makes of the graph in the file of the mount at `root` in
        // its place; its nodes have their times (inner::definition::Times). If the
        // file changes meanwhile, `edit` is called again with what is there then.
        // What it throws leaves the file as it is. Throws std::runtime_error.
        void Change(const std::filesystem::path& root, const Edit& edit) const;

      private:
        // How often to do an edit again when the file changes under it.
        static constexpr int kTries = 5;

        const ::empiric::inner::mounts::Registry& mounts_;
        const ::empiric::inner::source::Loader& loader_;
        const ::empiric::inner::source::Saver& saver_;
    };

}
