#include <string>

#include "cmd/empiricd/inner/files/draft_store.h"
#include "cmd/empiricd/unit_mount.h"
#include "unit.h"

namespace empiric::cmd::empiricd {

    DOCTEST_TEST_CASE("DraftStore: a file of nodes/ that is not a .pbtxt is a draft") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        const std::string file = mount.File();
        DOCTEST_CHECK(mount.Put("/nodes/y.pbtxt~", "anything") == 0);
        DOCTEST_CHECK(mount.Append("/nodes/y.pbtxt~", " more") == 0);
        DOCTEST_CHECK(mount.Get("/nodes/y.pbtxt~") == "anything more");
        DOCTEST_CHECK(mount.Put("/nodes/y.pbtxt~", "new") == 0);
        DOCTEST_CHECK(mount.Get("/nodes/y.pbtxt~") == "new");
        DOCTEST_CHECK(mount.Names("/nodes") == "w.pbtxt x.pbtxt y.pbtxt y.pbtxt~");
        DOCTEST_CHECK(mount.File() == file);
        DOCTEST_CHECK(mount.Remove("/nodes/y.pbtxt~") == 0);
        DOCTEST_CHECK_FALSE(mount.Has("/nodes/y.pbtxt~"));
    }

    DOCTEST_TEST_CASE("DraftStore: a directory is not one whose name starts the same") {
        inner::files::DraftStore drafts;
        drafts.Make("/nodes/ab/x");
        drafts.Make("/nodes/a/b/y");
        DOCTEST_CHECK(drafts.Names("/nodes") == std::set<std::string>{"a", "ab"});
        DOCTEST_CHECK(drafts.Names("/nodes/a") == std::set<std::string>{"b"});
        drafts.RenameDir("/nodes/a", "/nodes/c");
        DOCTEST_CHECK_FALSE(drafts.HasUnder("/nodes/a"));
        DOCTEST_CHECK(drafts.Find("/nodes/c/b/y"));
        DOCTEST_CHECK(drafts.Find("/nodes/ab/x"));
    }

}
