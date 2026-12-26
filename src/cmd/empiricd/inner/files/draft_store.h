// The drafts of a mount: the files beside one that can be changed, a node or the
// file of a function, whose names are not of one, such as sed1a2b3c or y.pbtxt~.
// Editors and sed -i write them there. They are kept in memory only: not in the
// graph, not checked, gone at the unmount. rename() of one onto a file that can
// be changed writes that file. Where nothing can be changed there are none.
//
// A path is as FUSE gives it: "/nodes/dense/y.pbtxt~". Which paths may be drafts
// is for the caller: see IsDraftPath().

#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>

#include "inner/layout/location.h"

namespace empiric::cmd::empiricd::inner::files {

    class DraftStore {
      public:
        // The largest text of a draft, in bytes.
        static constexpr size_t kMaxSize = 64 << 20;

        // The text of a draft. An open file keeps it, however the draft is renamed
        // or removed, as a file of a disk.
        struct Draft {
            mutable std::mutex mutex;
            std::string text;
            int64_t mtime = 0;
        };

        // Whether a file at `location` is a draft: a name of an area that is not of
        // a node, or one beside the file of a function. The same location of an area
        // is of a scope, when the path is a directory.
        static bool IsDraftPath(const std::optional<::empiric::inner::layout::Location>& location) {
            if (!location) {
                return false;
            }

            return location->kind == ::empiric::inner::layout::Kind::kFunctionDraft ||
                (location->kind == ::empiric::inner::layout::Kind::kScope &&
                 !location->name.empty());
        }

        // The draft at `path`; none if there is none.
        std::shared_ptr<Draft> Find(const std::string& path) const;
        // A new empty draft at `path`, in place of one there.
        std::shared_ptr<Draft> Make(const std::string& path);
        // Whether there was a draft at `path` to remove.
        bool Remove(const std::string& path);
        // Gives the draft at `from` the path `to`, in place of one there.
        void Rename(const std::string& from, const std::string& to);
        // Moves the drafts in the directory `from` into `to`, as their directory is
        // renamed.
        void RenameDir(const std::string& from, const std::string& to);
        // Whether a draft is in the directory `dir`, however deep.
        bool HasUnder(const std::string& dir) const;
        // What the drafts add to the directory `dir`: their names there, and the
        // names of its directories that have drafts.
        std::set<std::string> Names(const std::string& dir) const;

      private:
        mutable std::mutex mutex_;
        std::map<std::string, std::shared_ptr<Draft>> drafts_;
    };

}
