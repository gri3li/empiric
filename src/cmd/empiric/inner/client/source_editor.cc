#include "cmd/empiric/inner/client/source_editor.h"

#include <optional>
#include <stdexcept>
#include <system_error>

#include "inner/mounts/mount.h"
#include "inner/source/stamp.h"

namespace empiric::cmd::empiric::inner::client {

    void SourceEditor::Change(const std::filesystem::path& root, const Edit& edit) const {
        const std::optional<::empiric::inner::mounts::Mount> mount = mounts_.Find(
            ::empiric::inner::mounts::Mount::Path(root.string())
        );
        if (!mount) {
            throw std::runtime_error(root.string() + ": not a mount of empiricd");
        }
        const std::string& file = mount->graph;
        for (int i = 0; i < kTries; ++i) {
            const std::optional<::empiric::inner::source::Stamp> stamp =
                ::empiric::inner::source::Stamp::Of(file);
            if (!stamp) {
                throw std::runtime_error(
                    file +
                    ": the graph file of the mount is not there\nhint: run it where "
                    "empiricd runs, and the file is"
                );
            }
            if (saver_.Save(edit(loader_.Load(file)), file, stamp)) {
                // empiricd reads it at the next look at the mount: this one.
                std::error_code error;
                if (!std::filesystem::exists(root / "nodes", error)) {
                    throw std::runtime_error(
                        root.string() + ": the mount is gone; " + file + " is changed"
                    );
                }

                return;
            }
        }
        throw std::runtime_error(file + ": another program goes on changing it");
    }

}
