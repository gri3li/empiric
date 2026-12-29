#include <cerrno>
#include <string>

#include "cmd/empiricd/handlers/mkdir.h"
#include "cmd/empiricd/unit_mount.h"
#include "unit.h"

namespace empiric::cmd::empiricd {

    DOCTEST_TEST_CASE("MkDir, RmDir: a scope is there by its .keep") {
        UnitMount mount(UnitMount::Data("scopes.pbtxt"));
        DOCTEST_CHECK(mount.MakeDir("/nodes/new") == 0);
        DOCTEST_CHECK(mount.Names("/nodes/new") == ".keep.pbtxt");
        DOCTEST_CHECK(
            mount.Get("/nodes/new/.keep.pbtxt").find("op: \"NoOp\"") != std::string::npos
        );
        DOCTEST_CHECK(mount.MakeDir("/nodes/new") == EEXIST);
        DOCTEST_CHECK(mount.MakeDir("/nodes/layer") == EEXIST);
        DOCTEST_CHECK(mount.RemoveDir("/nodes/layer") == ENOTEMPTY);
        DOCTEST_CHECK(mount.RemoveDir("/nodes/nope") == ENOENT);
        DOCTEST_CHECK(mount.RemoveDir("/nodes/new") == 0);
        DOCTEST_CHECK_FALSE(mount.Has("/nodes/new"));
        DOCTEST_CHECK(mount.MakeDir("/library/SquareOf/nodes/s") == ENOENT);
    }

    DOCTEST_TEST_CASE("MkDir: a node written into the scope takes the .keep away") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(mount.MakeDir("/nodes/a") == 0);
        DOCTEST_CHECK(mount.MakeDir("/nodes/a/b") == 0);
        // A .keep keeps every scope that mkdir -p makes.
        DOCTEST_CHECK(mount.Names("/nodes/a") == ".keep.pbtxt b");
        DOCTEST_CHECK(mount.Put("/nodes/a/b/q.pbtxt", "op: \"NoOp\"") == 0);
        DOCTEST_CHECK(mount.Names("/nodes/a") == "b");
        DOCTEST_CHECK(mount.Names("/nodes/a/b") == "q.pbtxt");
        // A scope with no node is not there.
        DOCTEST_CHECK(mount.Remove("/nodes/a/b/q.pbtxt") == 0);
        DOCTEST_CHECK_FALSE(mount.Has("/nodes/a"));
    }

    DOCTEST_TEST_CASE("MkDir, RmDir: a function and a scope of its body") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        DOCTEST_CHECK(mount.MakeDir("/library/SquareOf") == EEXIST);
        DOCTEST_CHECK(mount.MakeDir("/library/MatMul") == EEXIST);
        DOCTEST_CHECK(mount.MakeDir("/library/Twice") == 0);
        DOCTEST_CHECK(mount.Names("/library") == "SquareOf Twice");
        DOCTEST_CHECK(
            mount.Put(
                "/library/Twice/function.pbtxt",
                "signature { name: \"ignored\" output_arg { name: \"y\" type: DT_FLOAT } } "
                "ret { key: \"y\" value: \"later:z:0\" }"
            ) == 0
        );
        DOCTEST_CHECK(
            mount.Get("/library/Twice/function.pbtxt").find("name: \"Twice\"") != std::string::npos
        );
        DOCTEST_CHECK(mount.MakeDir("/library/Twice/nodes/s") == 0);
        DOCTEST_CHECK(mount.Names("/library/Twice/nodes") == "s");
        DOCTEST_CHECK(mount.RemoveDir("/library/Twice/nodes") == EPERM);
        DOCTEST_CHECK(mount.RemoveDir("/library/Twice") == ENOTEMPTY);
        DOCTEST_CHECK(mount.Remove("/library/Twice/function.pbtxt") == EPERM);
        DOCTEST_CHECK(mount.RemoveDir("/library/Twice/nodes/s") == 0);
        DOCTEST_CHECK(mount.RemoveDir("/library/Twice") == 0);
        DOCTEST_CHECK(mount.Names("/library") == "SquareOf");
        DOCTEST_CHECK(mount.MakeDir("/mine") == EPERM);
    }

}
