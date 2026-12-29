#include <cerrno>
#include <fcntl.h>
#include <string>
#include <vector>

#include "cmd/empiric/unit_client.h"
#include "cmd/empiricd/handlers/open.h"
#include "cmd/empiricd/inner/resources/reader.h"
#include "cmd/empiricd/unit_mount.h"
#include "unit.h"

namespace empiric::cmd::empiricd {

    // The errno of an open of a resource for reading.
    static int Opened(const char* path) {
        fuse_file_info info{};
        info.flags = O_RDONLY;

        return -handlers::Open(path, &info);
    }

    // A client of the graph of tests/data/, with no values of a test before.
    class Values {
      public:
        explicit Values(const std::string& graph)
            : client_(UnitMount::Data(graph), UnitMount::Server()) {
            client_.mount().Clean();
        }

        UnitMount& mount() { return client_.mount(); }

        // Runs nodes, such as {"w/assign"}; whether all went well.
        bool Run(const std::vector<std::string>& nodes) {
            for (const std::string& node : nodes) {
                if (client_.Run({"node", "run", "nodes/" + node + ".pbtxt"}).code != 0) {
                    return false;
                }
            }

            return true;
        }

      private:
        empiric::UnitClient client_;
    };

    DOCTEST_TEST_CASE("resources: what the graph declares, by scope") {
        {
            UnitMount mount(UnitMount::Data("variables.pbtxt"));
            DOCTEST_CHECK(mount.Names("/resources") == "dense v w");
            DOCTEST_CHECK(mount.Names("/resources/dense") == "kernel");
        }
        {
            // Not a table of its session only.
            UnitMount mount(UnitMount::Data("tables.pbtxt"));
            DOCTEST_CHECK(mount.Names("/resources") == "counts embeddings vocab");
        }
        UnitMount mount(UnitMount::Data("iterators.pbtxt"));
        DOCTEST_CHECK(mount.Names("/resources") == "it");
    }

    DOCTEST_TEST_CASE("resources: the value of a variable, until it is removed") {
        Values values("variables.pbtxt");
        UnitMount& mount = values.mount();
        DOCTEST_CHECK(Opened("/resources/w") == ENODATA);
        DOCTEST_REQUIRE(values.Run({"w/assign", "dense/kernel/assign", "v/assign"}));
        DOCTEST_CHECK(mount.Get("/resources/w") == "[1 2]\n");
        DOCTEST_CHECK(mount.Get("/resources/dense/kernel") == "[[1 2]\n [3 4]]\n");
        DOCTEST_CHECK(mount.Get("/resources/v") == "5\n");
        DOCTEST_CHECK(mount.Remove("/resources/w") == 0);
        DOCTEST_CHECK(Opened("/resources/w") == ENODATA);
        DOCTEST_CHECK(mount.Names("/resources") == "dense v w");
        DOCTEST_CHECK(mount.Has("/nodes/w.pbtxt"));
        DOCTEST_CHECK(mount.Remove("/resources/dense") == EISDIR);
        // TensorFlow destroys a VariableV2 only with its container.
        DOCTEST_CHECK(mount.Remove("/resources/v") == EPERM);
        DOCTEST_CHECK(mount.Get("/resources/v") == "5\n");
    }

    DOCTEST_TEST_CASE("resources: a value outlives the node that declares it") {
        Values values("variables.pbtxt");
        UnitMount& mount = values.mount();
        DOCTEST_REQUIRE(values.Run({"w/assign"}));
        const std::string w = mount.Get("/nodes/w.pbtxt");
        DOCTEST_CHECK(mount.Remove("/nodes/w/assign.pbtxt") == 0);
        DOCTEST_CHECK(mount.Remove("/nodes/w.pbtxt") == 0);
        DOCTEST_CHECK(mount.Names("/resources") == "dense v");
        DOCTEST_CHECK(Opened("/resources/w") == ENOENT);
        DOCTEST_CHECK(mount.Put("/nodes/w.pbtxt", w) == 0);
        DOCTEST_CHECK(mount.Get("/resources/w") == "[1 2]\n");
    }

    DOCTEST_TEST_CASE("resources: a table, a line an entry, sorted") {
        Values values("tables.pbtxt");
        UnitMount& mount = values.mount();
        DOCTEST_CHECK(Opened("/resources/vocab") == ENODATA);
        DOCTEST_REQUIRE(values.Run({"vocab/init", "counts/insert", "embeddings/insert"}));
        const std::string vocab = "\"apple\"\t3\n\"pear\"\t7\n";
        DOCTEST_CHECK(mount.Get("/resources/vocab") == vocab);
        DOCTEST_CHECK(mount.Get("/resources/counts") == "1\t1.5\n2\t0.5\n");
        DOCTEST_CHECK(mount.Get("/resources/embeddings") == "\"a\"\t[1 2]\n");
        DOCTEST_CHECK(mount.Remove("/resources/vocab") == 0);
        DOCTEST_CHECK(Opened("/resources/vocab") == ENODATA);
        DOCTEST_CHECK(values.Run({"vocab/init"}));
        DOCTEST_CHECK(mount.Get("/resources/vocab") == vocab);
    }

    DOCTEST_TEST_CASE("resources: an iterator is not read, as that moves it") {
        Values values("iterators.pbtxt");
        UnitMount& mount = values.mount();
        DOCTEST_REQUIRE(values.Run({"it/make", "it/next"}));
        DOCTEST_CHECK(Opened("/resources/it") == EPERM);
        DOCTEST_CHECK(mount.Remove("/resources/it") == 0);
        DOCTEST_CHECK_FALSE(values.Run({"it/next"}));
        DOCTEST_CHECK(values.Run({"it/make", "it/next"}));
    }

}
