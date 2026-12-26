// The operation rename of FUSE: renames a node or a scope, and the inputs follow;
// or writes a node or the file of a function with the text of a draft; or makes a
// draft of a node.

#pragma once

#include <cerrno>
#include <linux/fs.h>
#include <memory>
#include <mutex>
#include <optional>
#include <sys/stat.h>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/files/handle.h"
#include "cmd/empiricd/inner/graph/change_error.h"

namespace empiric::cmd::empiricd::handlers {

    // A draft to a draft, or onto a node or the file of a function: that writes it
    // with its text, as close() of a written file does, and removes the draft. A
    // refused one stays.
    inline int RenameDraft(
        const std::shared_ptr<inner::files::DraftStore::Draft>& draft,
        const char* from,
        const char* to,
        unsigned int flags
    ) {
        Container& container = Container::Current();
        if ((flags & RENAME_NOREPLACE) && container.reader().Find(to)) {
            return -EEXIST;
        }
        const std::optional<::empiric::inner::layout::Location> location =
            ::empiric::inner::layout::Location::Parse(to);
        if (inner::files::DraftStore::IsDraftPath(location)) {
            container.drafts().Rename(from, to);

            return 0;
        }
        if (!location || !inner::files::Handle::IsWritable(*location)) {
            return -EPERM;
        }
        inner::files::Handle handle;
        handle.path = to;
        handle.location = *location;
        handle.dirty = true;
        {
            const std::lock_guard lock(draft->mutex);
            handle.text = draft->text;
        }
        const int result = container.committer().Commit(handle);
        if (result == 0) {
            container.drafts().Remove(from);
        }

        // Not EINVAL: of rename(), mv reads it as "a subdirectory of itself".
        return result == -EINVAL ? -EPERM : result;
    }

    // A node to a draft, as an editor moves a file aside before it writes a new
    // one: the node leaves the graph, and what takes it stays as it is, so that
    // it takes the new one. The draft has the text of the file.
    inline int RenameToDraft(
        const ::empiric::inner::layout::Location& node,
        const char* from,
        const char* to,
        unsigned int flags
    ) {
        Container& container = Container::Current();
        const std::optional<inner::files::Entry> taken = container.reader().Find(to);
        if (taken && ((flags & RENAME_NOREPLACE) || S_ISDIR(taken->mode))) {
            return -EEXIST;
        }
        const std::optional<inner::files::Entry> entry = container.reader().Find(from);
        if (!entry) {
            return -ENOENT;
        }
        const int result = container.runner().Run("mv", from, [&] {
            container.nodes().Remove(node.name, node.function);
        });
        if (result == 0) {
            const std::shared_ptr<inner::files::DraftStore::Draft> draft = container.drafts().Make(
                to
            );
            const std::lock_guard lock(draft->mutex);
            draft->text = entry->content;
        }

        return result;
    }

    // A node to a node, or a scope to a scope, in one area: the graph or the body
    // of a function, EPERM between two; or a function to a function. A taken
    // name gives EEXIST: nothing is replaced.
    inline int Rename(const char* from, const char* to, unsigned int flags) {
        if (flags & RENAME_EXCHANGE) {
            return -EINVAL;
        }
        if (const std::shared_ptr<inner::files::DraftStore::Draft> draft =
                Container::Current().drafts().Find(from)) {
            return RenameDraft(draft, from, to, flags);
        }
        const std::optional<::empiric::inner::layout::Location> a =
            ::empiric::inner::layout::Location::Parse(from);
        const std::optional<::empiric::inner::layout::Location> b =
            ::empiric::inner::layout::Location::Parse(to);
        if (a && a->kind == ::empiric::inner::layout::Kind::kNode &&
            inner::files::DraftStore::IsDraftPath(b)) {
            return RenameToDraft(*a, from, to, flags);
        }
        if (a && a->kind == ::empiric::inner::layout::Kind::kFunction) {
            return Container::Current().runner().Run("mv", from, [&] {
                throw inner::graph::ChangeError(
                    EPERM,
                    "the file of a function stays with it: write a new one over it"
                );
            });
        }
        if (!a || !b || a->kind != b->kind) {
            return -EPERM;
        }
        Container& container = Container::Current();
        if (a->kind == ::empiric::inner::layout::Kind::kFunctionDir) {
            const int result = container.runner().Run("mv", from, [&] {
                container.functions().Rename(a->function, b->function);
                container.drafts().RenameDir(from, to);
            });

            // Of a bad name not EINVAL, which mv reads as "a subdirectory of itself",
            // and of the name of an op not EEXIST: there is no such directory.
            const bool refused = result == -EINVAL ||
                (result == -EEXIST && !container.reader().Find(to));

            return refused ? -EPERM : result;
        }
        if (a->name.empty() || b->name.empty()) {
            return -EPERM;
        }
        // Not EXDEV: mv would copy the files then, and an input of a body is not
        // one of the graph.
        if (a->function != b->function) {
            return Container::Current().runner().Run("mv", from, [&] {
                throw inner::graph::ChangeError(
                    EPERM,
                    "a node moves within the graph or within one body only"
                );
            });
        }
        if (a->kind == ::empiric::inner::layout::Kind::kNode) {
            return Container::Current().runner().Run("mv", from, [&] {
                container.nodes().Rename(a->name, b->name, a->function);
            });
        }
        if (a->kind == ::empiric::inner::layout::Kind::kScope) {
            // A scope that only its drafts keep has nothing in the graph to move.
            if (container.drafts().HasUnder(from) && !container.reader().Find(to)) {
                const int result = container.runner().Run("mv", from, [&] {
                    try {
                        container.scopes().Rename(a->name, b->name, a->function);
                    } catch (const inner::graph::ChangeError& error) {
                        if (error.code != ENOENT) {
                            throw;
                        }
                    }
                });
                if (result == 0) {
                    container.drafts().RenameDir(from, to);
                }

                return result;
            }

            return Container::Current().runner().Run("mv", from, [&] {
                container.scopes().Rename(a->name, b->name, a->function);
                container.drafts().RenameDir(from, to);
            });
        }

        return -EPERM;
    }

}
