// An open file, kept by FUSE as fuse_file_info::fh.
//
// A draft (draft_store.h) is written as it is, with nothing to commit.
//
// A file open for writing keeps its text in its handle; close() commits it
// (flush): a node, or the whole graph for graph.pbtxt. Nothing else is kept
// besides the graph: a file being made exists only until it is closed.
//
// A shell opens `> file`, moves it to stdout with dup2() and closes the first
// descriptor before it writes: a flush with nothing written commits nothing,
// or `cat g > graph.pbtxt` would save an empty graph first. Such a file, only
// emptied by O_TRUNC, is committed at its last close (release).

#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>

#include "cmd/empiricd/inner/files/draft_store.h"
#include "cmd/empiricd/inner/files/fuse_api.h"
#include "inner/layout/location.h"

namespace empiric::cmd::empiricd::inner::files {

    // A file open for reading keeps the text it had at open(), so one read sees one
    // version of the graph, as a file replaced by rename() keeps its text for
    // those who opened it.
    struct Handle {
        // The handle of an open file; none for a directory.
        static Handle* Of(const fuse_file_info* info) {
            // FUSE keeps the handle of a file as an integer.
            // NOLINTNEXTLINE(performance-no-int-to-ptr)
            return reinterpret_cast<Handle*>(info->fh);
        }

        // Whether a file of the tree may be written: a node, of the graph or of a
        // body, the file of a function, or graph.pbtxt.
        static bool IsWritable(const ::empiric::inner::layout::Location& location) {
            return location.kind == ::empiric::inner::layout::Kind::kGraph ||
                location.kind == ::empiric::inner::layout::Kind::kNode ||
                location.kind == ::empiric::inner::layout::Kind::kFunction;
        }

        void Keep(fuse_file_info* info) { info->fh = reinterpret_cast<uint64_t>(this); }

        mutable std::mutex mutex;
        std::string path;
        ::empiric::inner::layout::Location location;
        std::string text; // the whole file: as at open(), or as written so far
        bool reading = false; // open for reading: nothing to commit
        bool dirty = false; // changed since the last commit, by O_TRUNC too
        bool written = false; // by write() or truncate(), not by O_TRUNC alone
        // Of a draft open for writing, whose text it reads and writes in place of
        // `text`; none for the rest, and nothing of it is committed.
        std::shared_ptr<DraftStore::Draft> draft;
    };

}
