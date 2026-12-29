#include <string>
#include <vector>

#include "cmd/empiric/unit_client.h"
#include "unit.h"

namespace empiric::cmd::empiric {

    using empiricd::UnitMount;

    static bool Contains(const std::string& text, const std::string& part) {
        return text.find(part) != std::string::npos;
    }

    // Runs nodes of one graph.
    class Runs {
      public:
        explicit Runs(const std::string& text)
            : client_(text, UnitMount::Server()) {}

        UnitClient& client() { return client_; }

        UnitClient::Result Run(const std::string& node, std::vector<std::string> args = {}) {
            args.insert(args.begin(), {"node", "run", "nodes/" + node + ".pbtxt"});

            return client_.Run(args);
        }

        // The error of a run that fails with the exit code `code`.
        std::string Refused(int code, const std::string& node, std::vector<std::string> args = {}) {
            const UnitClient::Result result = Run(node, std::move(args));
            DOCTEST_CHECK(result.code == code);
            DOCTEST_CHECK(result.out.empty());

            return result.err;
        }

      private:
        UnitClient client_;
    };

    DOCTEST_TEST_CASE("node run: the outputs") {
        Runs runs(UnitMount::Data("mul.pbtxt"));
        const UnitClient::Result one = runs.Run("y", {"--input", "x=3"});
        DOCTEST_CHECK(one.code == 0);
        DOCTEST_CHECK(one.out == "6\n");
        DOCTEST_CHECK(one.err.empty());
        DOCTEST_CHECK(runs.Run("y", {"--input", "x=1,2,3"}).out == "[2 4 6]\n");
        DOCTEST_CHECK(runs.Run("y", {"--input", "x=[[1 2] [3 4]]"}).out == "[[2 4]\n [6 8]]\n");
        const std::string two = "y:0 = 6\nw:0 = 2\n";
        DOCTEST_CHECK(runs.Run("y", {"--input", "x=3", "--output", "w"}).out == two);
        // Names and values are data: never painted.
        DOCTEST_CHECK(runs.Run("y", {"--input", "x=3", "--output", "w", "--color"}).out == two);
        DOCTEST_CHECK(runs.Run("y", {"--input", "x=3", "-vv"})
                          .err.starts_with("empiric: run y on " + UnitMount::Server() + "\n"));
        // A node with no outputs prints nothing.
        runs.client().Run({"node", "mk", "nodes/none.pbtxt", "NoOp"});
        const UnitClient::Result none = runs.Run("none");
        DOCTEST_CHECK(none.code == 0);
        DOCTEST_CHECK(none.out.empty());
    }

    DOCTEST_TEST_CASE("node run: a wrong command line is refused with 2") {
        Runs runs(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(Contains(runs.Refused(2, "y", {"--input", "x=abc"}), "not a number"));
        DOCTEST_CHECK(
            Contains(runs.Refused(2, "y", {"--input", "x=1", "--output", "nope"}), "no node nope")
        );
        for (const std::string mode : {"bad", "full-tensor"}) {
            DOCTEST_CHECK(Contains(
                runs.Refused(2, "y", {"--input", "x=1", "--debug=" + mode}),
                mode +
                    ": not a mode, such as no-tensor, curt-health, concise-health, full-health, "
                    "shape"
            ));
        }
        DOCTEST_CHECK(Contains(
            runs.Refused(2, "y", {"--input", "x=1", "--stat=no-tensor"}),
            "no-tensor: not a mode, such as curt-health, concise-health, full-health, shape, "
            "numerics"
        ));
    }

    DOCTEST_TEST_CASE("node run: the hint names each placeholder with no value") {
        Runs runs(UnitMount::Data("mul.pbtxt"));
        const std::string error = runs.Refused(1, "y");
        DOCTEST_CHECK(Contains(error, "You must feed a value for placeholder"));
        DOCTEST_CHECK(error.ends_with("hint: --input x=<float>\n"));
        runs.client().Run(
            {"node",
             "mk",
             "nodes/k.pbtxt",
             "Placeholder",
             "--attr",
             "dtype=int32",
             "--attr",
             "shape=[? 3]"}
        );
        runs.client().Run({"node", "mk", "nodes/u.pbtxt", "Identity", "--input", "k"});
        DOCTEST_CHECK(runs.Refused(1, "y", {"--output", "u"})
                          .ends_with("hint: --input x=<float> --input k=<int32 [? 3]>\n"));
        // Not one that is given.
        DOCTEST_CHECK(runs.Refused(1, "y", {"--output", "u", "--input", "x=1"})
                          .ends_with("hint: --input k=<int32 [? 3]>\n"));
    }

    // Of names of its own: the server keeps a VariableV2 until the end of the tests.
    DOCTEST_TEST_CASE("node run: the hint names the node that sets a variable") {
        Runs runs(R"(
            node { name: "old" op: "VariableV2" attr { key: "dtype" value { type: DT_FLOAT } }
                   attr { key: "shape" value { shape { } } }
                   attr { key: "shared_name" value { s: "unset_old" } } }
            node { name: "new" op: "VarHandleOp" attr { key: "dtype" value { type: DT_FLOAT } }
                   attr { key: "shape" value { shape { } } }
                   attr { key: "shared_name" value { s: "unset_new" } } }
            node { name: "five" op: "Const" attr { key: "dtype" value { type: DT_FLOAT } }
                   attr { key: "value" value { tensor { dtype: DT_FLOAT tensor_shape { } float_val: 5 } } } }
            node { name: "old/set" op: "Assign" input: "old" input: "five" }
            node { name: "new/set" op: "AssignVariableOp" input: "new" input: "five" }
            node { name: "read" op: "ReadVariableOp" input: "new"
                   attr { key: "dtype" value { type: DT_FLOAT } } }
        )");
        DOCTEST_CHECK(Contains(
            runs.Refused(1, "old"),
            "hint: old has no value yet: run nodes/old/set.pbtxt first"
        ));
        const std::string error = runs.Refused(1, "read");
        DOCTEST_CAPTURE(error);
        DOCTEST_CHECK(Contains(error, "has no value yet: run nodes/new/set.pbtxt first"));
        DOCTEST_CHECK(runs.Run("new/set").code == 0);
        DOCTEST_CHECK(runs.Run("read").out == "5\n");
    }

    DOCTEST_TEST_CASE("node run: what is broken beside the node does not stop it") {
        Runs runs(UnitMount::Data("broken.pbtxt"));
        DOCTEST_CHECK(runs.Run("y", {"--input", "x=3"}).out == "6\n");
        // By a function that calls another.
        DOCTEST_CHECK(runs.Run("z", {"--input", "x=3"}).out == "36\n");
        // A value that it does not need.
        DOCTEST_CHECK(runs.Run("w", {"--input", "x=3"}).out == "2\n");
        const std::string gone = "'no_input': Unknown input node 'gone'";
        DOCTEST_CHECK(Contains(runs.Refused(1, "no_input"), gone));
        DOCTEST_CHECK(Contains(runs.Refused(1, "bad"), gone));
        DOCTEST_CHECK(Contains(runs.Refused(1, "no_op"), "NoSuchOp"));
        DOCTEST_CHECK(Contains(runs.Refused(1, "no_function", {"--input", "x=3"}), "Gone"));
        DOCTEST_CHECK(Contains(runs.Refused(1, "wrong_type", {"--input", "x=3"}), "wrong_type"));
        DOCTEST_CHECK(Contains(runs.Refused(1, "wrong_function", {"--input", "x=3"}), "gone"));
    }

    DOCTEST_TEST_CASE("node run: a node of a body is not run alone") {
        Runs runs(UnitMount::Data("square.pbtxt"));
        const UnitClient::Result result = runs.client().Run(
            {"node", "run", "library/SquareOf/nodes/mul.pbtxt"}
        );
        DOCTEST_CHECK(result.code == 1);
        DOCTEST_CHECK(Contains(result.err, "not run alone"));
    }

    DOCTEST_TEST_CASE("node run: --stat, a sum of each output") {
        Runs runs(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(
            runs.Run("y", {"--input", "x=[1 2 nan]", "--stat"}).out ==
            "y:0  type float  shape [3]  size 3  min 2  max 4  mean 3  nan 1  inf 0\n"
        );
        DOCTEST_CHECK(
            runs.Run("y", {"--input", "x=[[1 2] [3 4]]", "--stat=shape"}).out ==
            "y:0  type float  shape [2 2]  size 4\n"
        );
        DOCTEST_CHECK(
            runs.Run("y", {"--input", "x=[-1 0 inf]", "--stat=full-health"}).out ==
            "y:0  type float  rank 1  size 3  -inf 0  +inf 1  nan 0  negative 1  zero 1  "
            "positive 0\n"
        );
        DOCTEST_CHECK(
            runs.Run("y", {"--input", "x=3", "--output", "w", "--stat"}).out ==
            "y:0  type float  shape []  size 1  min 6  max 6  mean 6  nan 0  inf 0\n"
            "w:0  type float  shape []  size 1  min 2  max 2  mean 2  nan 0  inf 0\n"
        );
        // An output to a file is written, not summed.
        const std::filesystem::path file = runs.client().root().parent_path() / "y.npy";
        DOCTEST_CHECK(
            runs.Run(
                    "y",
                    {"--input",
                     "x=3",
                     "--output",
                     "y=@" + file.string(),
                     "--output",
                     "w",
                     "--stat=shape"}
            )
                .out == "w:0  type float  shape []  size 1\n"
        );
        DOCTEST_CHECK(std::filesystem::file_size(file) > 0);
        runs.client().Run(
            {"node",
             "mk",
             "nodes/s.pbtxt",
             "Const",
             "--attr",
             "dtype=string",
             "--attr",
             "value=[\"a\" \"bc\"]"}
        );
        DOCTEST_CHECK(runs.Run("s", {"--stat"}).out == "s:0  type string  no sum of numerics\n");
        DOCTEST_CHECK(
            runs.Run("y", {"--input", "x=3", "--stat=shape", "--color"}).out ==
            "y:0  type \033[94mfloat\033[0m  shape \033[94m[]\033[0m  size \033[94m1\033[0m\n"
        );
    }

    // A dataset calls a function by an attribute, not by its op.
    DOCTEST_TEST_CASE("node run: a dataset that maps a function") {
        Runs runs(UnitMount::Data("iterators.pbtxt"));
        UnitClient& client = runs.client();
        UnitMount& mount = client.mount();
        mount.Clean();
        DOCTEST_REQUIRE(mount.MakeDir("/library/Double") == 0);
        DOCTEST_REQUIRE(mount.Put("/library/Double/function.pbtxt", R"(
            signature { input_arg { name: "x" type: DT_INT64 } output_arg { name: "y" type: DT_INT64 } }
            ret { key: "y" value: "s:sum:0" }
        )") == 0);
        client.Run({"node", "mk", "library/Double/nodes/s.pbtxt", "AddN", "-i", "x", "-i", "x"});
        const auto map = [&client](const std::string& f, const std::string& shapes, bool dry) {
            std::vector<std::string> args = {
                "node",
                "mk",
                "nodes/map.pbtxt",
                "MapDataset",
                "--input",
                "range",
                "--attr",
                "f=" + f,
                "--attr",
                "output_types=[int64]",
                "--attr",
                "output_shapes=" + shapes,
            };
            if (dry) {
                args.emplace_back("--dry-run");
            }

            return client.Run(args);
        };
        DOCTEST_CHECK(
            map("Nope", "[[]]", true).err ==
            "empiric note: map: f: no function Nope; empiric fn mk makes it\n"
        );
        DOCTEST_CHECK(map("Double", "[[]]", false).code == 0);
        DOCTEST_CHECK(
            client.Run({"node", "ch", "nodes/it/make.pbtxt", "--input", "0=map"}).code == 0
        );
        DOCTEST_CHECK(runs.Run("it/make").code == 0);
        DOCTEST_CHECK(runs.Run("it/next").out == "0\n");
        DOCTEST_CHECK(runs.Run("it/next").out == "2\n");
        DOCTEST_CHECK(
            client.Run({"fn", "show", "--callers", "library/Double"}).out ==
            "callers\n  nodes/map.pbtxt  MapDataset\n"
        );
        DOCTEST_CHECK(
            Contains(client.Run({"fn", "rm", "library/Double"}).err, "called by nodes, which stay")
        );
        DOCTEST_CHECK(mount.Move("/library/Double", "/library/Twice") == 0);
        DOCTEST_CHECK(Contains(mount.Get("/nodes/map.pbtxt"), "func { name: \"Twice\" }"));
        client.Run({"node", "ch", "nodes/map.pbtxt", "--attr", "f=Nope"});
        DOCTEST_CHECK(
            client.Run({"check"}).out ==
            "nodes/map.pbtxt: f: no function Nope; empiric fn mk makes it\n"
        );
    }

}
