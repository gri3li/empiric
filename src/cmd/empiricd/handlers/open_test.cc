#include <fcntl.h>
#include <string>

#include "cmd/empiricd/handlers/open.h"
#include "cmd/empiricd/handlers/read.h"
#include "cmd/empiricd/handlers/release.h"
#include "cmd/empiricd/unit_mount.h"
#include "unit.h"

namespace empiric::cmd::empiricd {

    DOCTEST_TEST_CASE("Open: a file open for reading keeps the text it had") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        const char* path = "/.empiric/graph.pb";
        const std::string before = mount.Get(path);
        fuse_file_info info{};
        info.flags = O_RDONLY;
        DOCTEST_REQUIRE(handlers::Open(path, &info) == 0);
        DOCTEST_CHECK(mount.Remove("/nodes/y.pbtxt") == 0);
        std::string text(before.size() + 1, '\0');
        const int size = handlers::Read(path, text.data(), text.size(), 0, &info);
        text.resize(static_cast<size_t>(size));
        handlers::Release(path, &info);
        DOCTEST_CHECK(text == before);
        DOCTEST_CHECK(mount.Get(path) != before);
    }

}
