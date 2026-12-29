#include <cerrno>
#include <string>

#include "cmd/empiricd/handlers/rename.h"
#include "cmd/empiricd/unit_mount.h"
#include "unit.h"

namespace empiric::cmd::empiricd {

    static bool Contains(const std::string& text, const std::string& part) {
        return text.find(part) != std::string::npos;
    }

    DOCTEST_TEST_CASE("Rename: a node, and the inputs follow; a taken name is refused") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(mount.Move("/nodes/x.pbtxt", "/nodes/w.pbtxt") == EEXIST);
        DOCTEST_CHECK(mount.Move("/nodes/x.pbtxt", "/nodes/in/x.pbtxt") == 0);
        DOCTEST_CHECK(mount.Names("/nodes") == "in w.pbtxt y.pbtxt");
        DOCTEST_CHECK(Contains(mount.Get("/nodes/y.pbtxt"), "input: \"in/x\"\n  input: \"w\""));
        DOCTEST_CHECK(mount.Move("/nodes/nope.pbtxt", "/nodes/n.pbtxt") == ENOENT);
        DOCTEST_CHECK(mount.Move("/nodes/w.pbtxt", "/resources/w") == EPERM);
        DOCTEST_CHECK(mount.Move("/nodes", "/library") == EPERM);
    }

    DOCTEST_TEST_CASE("Rename: a scope, and the node of its name stays") {
        UnitMount mount(UnitMount::Data("scopes.pbtxt"));
        DOCTEST_CHECK(mount.Move("/nodes/layer", "/nodes/block") == 0);
        DOCTEST_CHECK(mount.Names("/nodes") == "block layer.pbtxt x.pbtxt");
        DOCTEST_CHECK(
            Contains(mount.Get("/nodes/layer.pbtxt"), "input: \"block/mul\"\n  input: \"^x\"")
        );
    }

    DOCTEST_TEST_CASE("Rename: into a scope of mkdir takes its .keep away") {
        UnitMount mount(UnitMount::Data("scopes.pbtxt"));
        DOCTEST_CHECK(mount.MakeDir("/nodes/block") == 0);
        DOCTEST_CHECK(mount.Move("/nodes/x.pbtxt", "/nodes/block/x.pbtxt") == 0);
        DOCTEST_CHECK(mount.Names("/nodes/block") == "x.pbtxt");
        DOCTEST_CHECK(mount.MakeDir("/nodes/outer") == 0);
        DOCTEST_CHECK(mount.MakeDir("/nodes/outer/inner") == 0);
        DOCTEST_CHECK(mount.Move("/nodes/layer", "/nodes/outer/inner/layer") == 0);
        DOCTEST_CHECK(mount.Names("/nodes/outer") == "inner");
        DOCTEST_CHECK(mount.Names("/nodes/outer/inner") == "layer");
        // An empty scope keeps its own, or it would be gone.
        DOCTEST_CHECK(mount.MakeDir("/nodes/empty") == 0);
        DOCTEST_CHECK(mount.Move("/nodes/empty", "/nodes/block/empty") == 0);
        DOCTEST_CHECK(mount.Names("/nodes/block/empty") == ".keep.pbtxt");
    }

    DOCTEST_TEST_CASE("Rename: a node of a body, whose ret follows, within the body only") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        const std::string body = "/library/SquareOf/nodes/";
        DOCTEST_CHECK(mount.Move(body + "mul.pbtxt", body + "m.pbtxt") == 0);
        DOCTEST_CHECK(Contains(mount.Get("/library/SquareOf/function.pbtxt"), "value: \"m:z:0\""));
        DOCTEST_CHECK(mount.Move(body + "m.pbtxt", "/nodes/m.pbtxt") == EPERM);
        DOCTEST_CHECK(mount.Has(body + "m.pbtxt"));
    }

    DOCTEST_TEST_CASE("Rename: a function, and its calls follow") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        // Not EINVAL or EEXIST, which mv would tell wrong.
        DOCTEST_CHECK(mount.Move("/library/SquareOf", "/library/Square") == EPERM);
        DOCTEST_CHECK(Contains(mount.Log(), "Square is an op of TensorFlow"));
        DOCTEST_CHECK(mount.MakeDir("/library/Other") == 0);
        DOCTEST_CHECK(mount.Move("/library/SquareOf", "/library/Other") == EEXIST);
        DOCTEST_CHECK(mount.Move("/library/SquareOf", "/library/Sq") == 0);
        DOCTEST_CHECK(mount.Names("/library") == "Other Sq");
        DOCTEST_CHECK(Contains(mount.Get("/nodes/y.pbtxt"), "op: \"Sq\""));
    }

    DOCTEST_TEST_CASE("Rename: a function, in a body and in the attributes of a While too") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        DOCTEST_CHECK(mount.MakeDir("/library/Twice") == 0);
        DOCTEST_CHECK(
            mount.Put("/library/Twice/nodes/a.pbtxt", "op: \"SquareOf\" input: \"x\"") == 0
        );
        const std::string loop = "op: \"While\" attr { key: \"T\" value { list { } } } "
                                 "attr { key: \"cond\" value { func { name: \"SquareOf\" } } } "
                                 "attr { key: \"body\" value { func { name: \"SquareOf\" } } }";
        DOCTEST_CHECK(mount.Put("/nodes/w.pbtxt", loop) == 0);
        const std::string before = mount.File();
        DOCTEST_CHECK(mount.Move("/library/SquareOf", "/library/bad name") == EPERM);
        DOCTEST_CHECK(Contains(mount.Log(), "a bad name of a function: 'bad name'"));
        DOCTEST_CHECK(mount.File() == before);
        DOCTEST_CHECK(mount.Move("/library/SquareOf", "/library/Sq") == 0);
        DOCTEST_CHECK_FALSE(Contains(mount.File(), "SquareOf"));
        DOCTEST_CHECK(Contains(mount.Get("/library/Twice/nodes/a.pbtxt"), "op: \"Sq\""));
    }

    DOCTEST_TEST_CASE("Rename: a draft onto a node writes it; a refused one stays") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(mount.Put("/nodes/new", "op: \"Add\" input: \"x\" input: \"w\"") == 0);
        DOCTEST_CHECK(mount.Move("/nodes/new", "/nodes/y.pbtxt", RENAME_NOREPLACE) == EEXIST);
        DOCTEST_CHECK(mount.Move("/nodes/new", "/nodes/y.pbtxt") == 0);
        DOCTEST_CHECK(Contains(mount.Get("/nodes/y.pbtxt"), "op: \"Add\""));
        DOCTEST_CHECK_FALSE(mount.Has("/nodes/new"));
        DOCTEST_CHECK(mount.Put("/nodes/bad", "op: \"NoSuchOp\"") == 0);
        DOCTEST_CHECK(mount.Move("/nodes/bad", "/nodes/y.pbtxt") == EPERM);
        DOCTEST_CHECK(Contains(mount.Get("/nodes/y.pbtxt"), "op: \"Add\""));
        DOCTEST_CHECK(mount.Has("/nodes/bad"));
        DOCTEST_CHECK(mount.Move("/nodes/bad", "/notes") == EPERM);
    }

    DOCTEST_TEST_CASE("Rename: a node aside is a draft, and comes back") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        const std::string text = mount.Get("/nodes/w.pbtxt");
        DOCTEST_CHECK(mount.Move("/nodes/w.pbtxt", "/nodes/w.pbtxt~") == 0);
        DOCTEST_CHECK(mount.Names("/nodes") == "w.pbtxt~ x.pbtxt y.pbtxt");
        DOCTEST_CHECK(mount.Get("/nodes/w.pbtxt~") == text);
        DOCTEST_CHECK(Contains(mount.Get("/nodes/y.pbtxt"), "input: \"w\""));
        DOCTEST_CHECK_FALSE(Contains(mount.File(), "name: \"w\""));
        DOCTEST_CHECK(mount.Move("/nodes/w.pbtxt~", "/nodes/w.pbtxt") == 0);
        DOCTEST_CHECK(mount.Get("/nodes/w.pbtxt") == text);
        // Not over a directory.
        DOCTEST_CHECK(mount.MakeDir("/nodes/s") == 0);
        DOCTEST_CHECK(mount.Move("/nodes/w.pbtxt", "/nodes/s") == EEXIST);
        DOCTEST_CHECK(mount.Has("/nodes/w.pbtxt"));
    }

    DOCTEST_TEST_CASE("Rename: a draft onto the file of a function, which does not go aside") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        const std::string f = "/library/SquareOf";
        std::string text = mount.Get(f + "/function.pbtxt");
        const std::string name = "name: \"SquareOf\"\n";
        text.insert(text.find(name) + name.size(), "description: \"A square.\"\n");
        DOCTEST_CHECK(mount.Put(f + "/new", text) == 0);
        DOCTEST_CHECK(mount.Names(f) == "function.pbtxt new nodes");
        DOCTEST_CHECK_FALSE(Contains(mount.File(), "A square."));
        DOCTEST_CHECK(mount.RemoveDir(f) == ENOTEMPTY);
        // The draft follows its function.
        DOCTEST_CHECK(mount.Move(f, "/library/Sq") == 0);
        DOCTEST_CHECK(mount.Move("/library/Sq/new", "/library/Sq/function.pbtxt") == 0);
        DOCTEST_CHECK(Contains(mount.File(), "description: \"A square.\""));
        DOCTEST_CHECK(mount.Names("/library/Sq") == "function.pbtxt nodes");
        DOCTEST_CHECK(mount.Put("/library/Sq/bad", "not a function") == 0);
        DOCTEST_CHECK(mount.Move("/library/Sq/bad", "/library/Sq/function.pbtxt") == EPERM);
        DOCTEST_CHECK(mount.Has("/library/Sq/bad"));
        DOCTEST_CHECK(mount.Move("/library/Sq/function.pbtxt", "/library/Sq/old") == EPERM);
        DOCTEST_CHECK(Contains(mount.Log(), "the file of a function stays with it"));
    }

    DOCTEST_TEST_CASE("Rename: a scope takes its drafts, one with drafts only too") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(mount.MakeDir("/nodes/s") == 0);
        DOCTEST_CHECK(mount.Put("/nodes/s/a~", "text") == 0);
        DOCTEST_CHECK(mount.RemoveDir("/nodes/s") == ENOTEMPTY);
        DOCTEST_CHECK(mount.Move("/nodes/s", "/nodes/t") == 0);
        DOCTEST_CHECK(mount.Get("/nodes/t/a~") == "text");
        DOCTEST_CHECK(mount.Remove("/nodes/t/.keep.pbtxt") == 0);
        DOCTEST_CHECK(mount.Names("/nodes/t") == "a~");
        DOCTEST_CHECK(mount.Move("/nodes/t", "/nodes/u") == 0);
        DOCTEST_CHECK(mount.Get("/nodes/u/a~") == "text");
        DOCTEST_CHECK(mount.Remove("/nodes/u/a~") == 0);
        DOCTEST_CHECK_FALSE(mount.Has("/nodes/u"));
    }

}
