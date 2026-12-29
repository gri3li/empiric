#include <cerrno>
#include <string>

#include "cmd/empiricd/handlers/write.h"
#include "cmd/empiricd/unit_mount.h"
#include "unit.h"

namespace empiric::cmd::empiricd {

    static bool Contains(const std::string& text, const std::string& part) {
        return text.find(part) != std::string::npos;
    }

    DOCTEST_TEST_CASE("Write: a new node, named by its path, is in the graph and its file") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        // In the block it is read in, or the fields alone.
        DOCTEST_CHECK(mount.Put("/nodes/z.pbtxt", "op: \"AddN\" input: \"y\" input: \"w\"") == 0);
        DOCTEST_CHECK(
            mount.Put("/nodes/a/b.pbtxt", "node { name: \"other\" op: \"Neg\" input: \"z\" }") == 0
        );
        DOCTEST_CHECK(mount.Names("/nodes") == "a w.pbtxt x.pbtxt y.pbtxt z.pbtxt");
        const std::string z = mount.Get("/nodes/z.pbtxt");
        DOCTEST_CHECK(Contains(z, "attr { key: \"N\" value { i: 2 } }"));
        DOCTEST_CHECK(Contains(z, "attr { key: \"T\" value { type: DT_FLOAT } }"));
        DOCTEST_CHECK(Contains(mount.Get("/nodes/a/b.pbtxt"), "name: \"a/b\""));
        DOCTEST_CHECK(Contains(mount.File(), "name: \"z\""));
        DOCTEST_CHECK(Contains(mount.File(), "name: \"a/b\""));
        DOCTEST_CHECK_FALSE(Contains(mount.File(), "other"));
    }

    DOCTEST_TEST_CASE("Write: a node in place of one, which gets its attributes anew") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(mount.Put("/nodes/y.pbtxt", "op: \"AddV2\" input: \"x\" input: \"w\"") == 0);
        DOCTEST_CHECK(Contains(mount.Get("/nodes/y.pbtxt"), "op: \"AddV2\""));
        DOCTEST_CHECK(Contains(mount.Get("/nodes/y.pbtxt"), "key: \"T\""));
        DOCTEST_CHECK(mount.Names("/nodes") == "w.pbtxt x.pbtxt y.pbtxt");
    }

    DOCTEST_TEST_CASE("Write: a node wrong in itself is refused, and nothing changes") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        const std::string file = mount.File();
        const auto refused = [&mount](const std::string& text, const std::string& why) {
            DOCTEST_CAPTURE(text);
            DOCTEST_CHECK(mount.Put("/nodes/e.pbtxt", text) == EINVAL);
            DOCTEST_CHECK_FALSE(mount.Has("/nodes/e.pbtxt"));
            const std::string log = mount.Log();
            DOCTEST_CAPTURE(log);
            DOCTEST_CHECK(Contains(log, why));
        };
        refused("op: \"NoSuchOp\"", "write /nodes/e.pbtxt: e: no op or function NoSuchOp");
        refused("op: \"Identity\" input: \"x:abc\"", "a bad input x:abc");
        refused(
            "not a node",
            "1:5: Message type \"tensorflow.NodeDef\" has no field named \"not\""
        );
        refused(
            "node { op: \"NoOp\" } node { op: \"NoOp\" }",
            "a node file has one node and nothing else"
        );
        refused(
            "op: \"Const\" attr { key: \"dtype\" value { type: DT_DOUBLE } } attr { key: \"value\" "
            "value { tensor { dtype: DT_FLOAT tensor_shape { } float_val: 2 } } }",
            "e: dtype is double, the value is float"
        );
        refused(
            "op: \"Const\" attr { key: \"dtype\" value { type: DT_DOUBLE } } attr { key: \"value\" "
            "value { tensor { dtype: DT_DOUBLE tensor_shape { } float_val: 2 } } }",
            "e: value: a tensor of double has its values in double_val, these are in float_val "
            "and read as 0"
        );
        refused(
            "op: \"Const\" attr { key: \"dtype\" value { type: DT_DOUBLE } } attr { key: \"value\" "
            "value { tensor { dtype: DT_DOUBLE tensor_shape { } tensor_content: \"1234\" } } }",
            "e: value: a tensor of double and of its shape has 8 bytes, this one 4"
        );
        DOCTEST_CHECK(mount.Put("/nodes/y.pbtxt", "op: \"NoSuchOp\"") == EINVAL);
        DOCTEST_CHECK(Contains(mount.Get("/nodes/y.pbtxt"), "op: \"Mul\""));
        DOCTEST_CHECK(mount.File() == file);
    }

    DOCTEST_TEST_CASE("Write: a node before its input gets its type once that is there") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        const std::string type = "key: \"T\" value { type: DT_FLOAT }";
        const std::string body = "/library/SquareOf/nodes/";
        DOCTEST_CHECK(mount.Put("/nodes/e.pbtxt", "op: \"Neg\" input: \"later\"") == 0);
        DOCTEST_CHECK(mount.Put(body + "e.pbtxt", "op: \"Neg\" input: \"later:output:0\"") == 0);
        DOCTEST_CHECK(Contains(mount.File(), "input: \"later\""));
        DOCTEST_CHECK_FALSE(Contains(mount.Get("/nodes/e.pbtxt"), "key: \"T\""));
        DOCTEST_CHECK_FALSE(Contains(mount.Get(body + "e.pbtxt"), "key: \"T\""));
        DOCTEST_CHECK(mount.Put("/nodes/later.pbtxt", "op: \"Identity\" input: \"x\"") == 0);
        DOCTEST_CHECK(mount.Put(body + "later.pbtxt", "op: \"Identity\" input: \"x\"") == 0);
        DOCTEST_CHECK(Contains(mount.Get("/nodes/e.pbtxt"), type));
        DOCTEST_CHECK(Contains(mount.Get(body + "e.pbtxt"), type));
    }

    DOCTEST_TEST_CASE("Write: the types of a chain, one by one, the graph broken between") {
        UnitMount mount(R"(
            node { name: "x" op: "Placeholder" attr { key: "dtype" value { type: DT_FLOAT } } }
            node { name: "a" op: "Neg" input: "x" attr { key: "T" value { type: DT_FLOAT } } }
        )");
        const std::string type = "attr { key: \"T\" value { type: DT_DOUBLE } }";
        DOCTEST_CHECK(mount.Put("/nodes/a.pbtxt", "op: \"Neg\" input: \"x\" " + type) == 0);
        DOCTEST_CHECK(Contains(mount.File(), "DT_DOUBLE"));
        DOCTEST_CHECK(Contains(mount.File(), "DT_FLOAT"));
        DOCTEST_CHECK(
            mount.Put(
                "/nodes/x.pbtxt",
                "op: \"Placeholder\" attr { key: \"dtype\" value { type: DT_DOUBLE } }"
            ) == 0
        );
        DOCTEST_CHECK_FALSE(Contains(mount.File(), "DT_FLOAT"));
    }

    DOCTEST_TEST_CASE("Write: a node of a body, with the inputs of a body") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        const std::string body = "/library/SquareOf/nodes";
        DOCTEST_CHECK(mount.Put(body + "/n.pbtxt", "op: \"Neg\" input: \"mul:z:0\"") == 0);
        DOCTEST_CHECK(mount.Names(body) == "mul.pbtxt n.pbtxt");
        DOCTEST_CHECK(Contains(mount.Get(body + "/n.pbtxt"), "input: \"mul:z:0\""));
        DOCTEST_CHECK(Contains(mount.File(), "name: \"n\""));
        DOCTEST_CHECK(mount.Put(body + "/q.pbtxt", "op: \"Mulx\" input: \"x\"") == EINVAL);
        DOCTEST_CHECK(mount.Remove(body + "/n.pbtxt") == 0);
        DOCTEST_CHECK(mount.Names(body) == "mul.pbtxt");
        DOCTEST_CHECK_FALSE(mount.Has("/nodes/n.pbtxt"));
    }

    DOCTEST_TEST_CASE("Write: UTF-8 is saved as it is, other bytes are escaped") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        const auto text = [](const std::string& value) {
            return "op: \"Const\" attr { key: \"dtype\" value { type: DT_STRING } } attr { key: "
                   "\"value\" value { tensor { dtype: DT_STRING tensor_shape { } string_val: \"" +
                value + "\" } } }";
        };
        DOCTEST_CHECK(mount.Put("/library/SquareOf/nodes/s.pbtxt", text("Квадрат")) == 0);
        DOCTEST_CHECK(mount.Put("/nodes/b.pbtxt", text("\\377")) == 0);
        std::string function = mount.Get("/library/SquareOf/function.pbtxt");
        const std::string name = "name: \"SquareOf\"\n";
        function.insert(function.find(name) + name.size(), "description: \"Квадрат числа.\"\n");
        DOCTEST_CHECK(mount.Put("/library/SquareOf/function.pbtxt", function) == 0);
        DOCTEST_CHECK(Contains(mount.File(), "string_val: \"Квадрат\""));
        DOCTEST_CHECK(Contains(mount.File(), "string_val: \"\\377\""));
        DOCTEST_CHECK(Contains(mount.File(), "description: \"Квадрат числа.\""));
        DOCTEST_CHECK(
            Contains(mount.Get("/library/SquareOf/function.pbtxt"), "\"Квадрат числа.\"")
        );
    }

    DOCTEST_TEST_CASE("Write: only where a file has a place") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        for (const std::string dir : {"", "/library", "/resources", "/.empiric", "/.empiric/ops"}) {
            DOCTEST_CAPTURE(dir);
            DOCTEST_CHECK(mount.Put(dir + "/notes.txt", "text") == EPERM);
        }
        DOCTEST_CHECK(mount.Names("/") == ".empiric library nodes resources");
    }

    DOCTEST_TEST_CASE("Remove: what takes the node keeps its input, and takes a new one") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(mount.Remove("/nodes/w.pbtxt") == 0);
        DOCTEST_CHECK(mount.Names("/nodes") == "x.pbtxt y.pbtxt");
        DOCTEST_CHECK(Contains(mount.File(), "input: \"w\""));
        DOCTEST_CHECK_FALSE(Contains(mount.File(), "name: \"w\""));
        DOCTEST_CHECK(mount.Remove("/nodes/w.pbtxt") == ENOENT);
    }

}
