#include <cerrno>
#include <filesystem>
#include <string>

#include "cmd/empiricd/inner/graph/committer.h"
#include "cmd/empiricd/unit_mount.h"
#include "unit.h"

namespace empiric::cmd::empiricd {

    static std::string Replaced(std::string text, const std::string& from, const std::string& to) {
        return text.replace(text.find(from), from.size(), to);
    }

    DOCTEST_TEST_CASE("Committer: a change of the file is in the mount, and is kept") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        mount.PutFile(Replaced(mount.File(), "float_val: 2", "float_val: 57"));
        DOCTEST_CHECK(mount.Get("/nodes/w.pbtxt").find("float_val: 57") != std::string::npos);
        DOCTEST_CHECK(mount.Log().find("another program has changed it") != std::string::npos);
        // Read by the change itself, with nothing looked at between.
        mount.PutFile(mount.File() + "node { name: \"n\" op: \"NoOp\" }\n");
        DOCTEST_CHECK(mount.Put("/nodes/m.pbtxt", "op: \"NoOp\" input: \"^n\"") == 0);
        DOCTEST_CHECK(mount.Names("/nodes") == "m.pbtxt n.pbtxt w.pbtxt x.pbtxt y.pbtxt");
        DOCTEST_CHECK(mount.File().find("float_val: 57") != std::string::npos);
        DOCTEST_CHECK(mount.File().find("name: \"n\"") != std::string::npos);
    }

    DOCTEST_TEST_CASE("Committer: while the file is no graph the mount keeps the one before") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        const std::string good = mount.File();
        const std::string bad = "<<<<<<< HEAD\n" + good;
        mount.PutFile(bad);
        DOCTEST_CHECK(mount.Names("/nodes") == "w.pbtxt x.pbtxt y.pbtxt");
        DOCTEST_CHECK(mount.Put("/nodes/n.pbtxt", "op: \"NoOp\"") == EIO);
        DOCTEST_CHECK(mount.File() == bad);
        const std::string log = mount.Log();
        DOCTEST_CHECK(log.find(mount.path() + ":1:1: ") != std::string::npos);
        // Once of the read and once of the write, not at each look.
        const std::string why = "another program has changed the file";
        const size_t first = log.find(why);
        DOCTEST_REQUIRE(first != std::string::npos);
        const size_t second = log.find(why, first + 1);
        DOCTEST_CHECK(second != std::string::npos);
        DOCTEST_CHECK(log.find(why, second + 1) == std::string::npos);
        mount.PutFile(good);
        DOCTEST_CHECK(mount.Put("/nodes/n.pbtxt", "op: \"NoOp\"") == 0);
        DOCTEST_CHECK(mount.Names("/nodes") == "n.pbtxt w.pbtxt x.pbtxt y.pbtxt");
    }

    DOCTEST_TEST_CASE("Committer: a file that is gone is made by the next change") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        std::filesystem::remove(mount.path());
        DOCTEST_CHECK(mount.Names("/nodes") == "w.pbtxt x.pbtxt y.pbtxt");
        DOCTEST_CHECK(mount.Put("/nodes/n.pbtxt", "op: \"NoOp\"") == 0);
        DOCTEST_CHECK(mount.File().find("name: \"w\"") != std::string::npos);
        DOCTEST_CHECK(mount.File().find("name: \"n\"") != std::string::npos);
    }

    DOCTEST_TEST_CASE("Committer: the times of what changes, and of the rest") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        const std::string mul = "/library/SquareOf/nodes/mul.pbtxt";
        const int64_t loaded = mount.Time("/.empiric/server");
        DOCTEST_CHECK(loaded > 0);
        for (const std::string path : {"/", "/nodes", "/nodes/y.pbtxt", "/.empiric/graph.pb"}) {
            DOCTEST_CAPTURE(path);
            DOCTEST_CHECK(mount.Time(path) == loaded);
        }
        const std::string file = mount.File();
        const int64_t old = 1'577'934'245;
        DOCTEST_CHECK(mount.Touch("/nodes/x.pbtxt", old) == 0);
        DOCTEST_CHECK(mount.Touch(mul, old) == 0);
        DOCTEST_CHECK(mount.Time("/nodes/x.pbtxt") == old * 1'000'000'000);
        DOCTEST_CHECK(mount.Time(mul) == old * 1'000'000'000);
        DOCTEST_CHECK(mount.Touch("/nodes/nope.pbtxt", old) == ENOENT);
        DOCTEST_CHECK(mount.File() == file); // not a change of the graph

        DOCTEST_CHECK(mount.Put("/nodes/z.pbtxt", "op: \"Identity\" input: \"y\"") == 0);
        const int64_t made = mount.Time("/nodes/z.pbtxt");
        DOCTEST_CHECK(made > loaded);
        DOCTEST_CHECK(mount.Time("/.empiric/graph.pb") >= made);
        DOCTEST_CHECK(mount.Time("/.empiric/server") == loaded);
        DOCTEST_CHECK(mount.Time("/nodes/x.pbtxt") == old * 1'000'000'000);
        DOCTEST_CHECK(mount.Time("/nodes/y.pbtxt") == loaded);
        // Written again with the same text.
        DOCTEST_CHECK(mount.Put("/nodes/z.pbtxt", mount.Get("/nodes/z.pbtxt")) == 0);
        DOCTEST_CHECK(mount.Time("/nodes/z.pbtxt") == made);
        // Moved, or of a function that is: a new file.
        DOCTEST_CHECK(mount.Move("/library/SquareOf", "/library/Sq") == 0);
        DOCTEST_CHECK(mount.Time("/library/Sq/nodes/mul.pbtxt") > made);
        // By another program.
        mount.PutFile(Replaced(mount.File(), "name: \"x\"", "name: \"x\" device: \"/cpu:0\""));
        DOCTEST_CHECK(mount.Time("/nodes/x.pbtxt") > made);
        DOCTEST_CHECK(mount.Time("/nodes/z.pbtxt") == made);
    }

}
