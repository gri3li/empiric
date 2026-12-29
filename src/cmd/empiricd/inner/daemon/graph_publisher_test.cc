#include <filesystem>
#include <set>
#include <string>
#include <vector>

#include "cmd/empiricd/inner/daemon/graph_publisher.h"
#include "cmd/empiricd/unit_mount.h"
#include "inner/definition/binary_formatter.h"
#include "inner/definition/text_parser.h"
#include "inner/events/reader.h"
#include "inner/events/tag.h"
#include "inner/log/logger.h"
#include "unit.h"

namespace empiric::cmd::empiricd {

    // As empiricd started again and again, within one second too. TensorBoard and
    // events::Reader read the files in the order of their names, and a file whose name
    // comes before is dropped, or read as steps that go back.
    DOCTEST_TEST_CASE("GraphPublisher: a later file has a later name, and the steps go on") {
        const UnitMount mount(UnitMount::Data("mul.pbtxt"));
        const std::filesystem::path logdir = std::filesystem::path(mount.path()).parent_path() /
            "published";
        const ::empiric::inner::events::Reader events;
        const ::empiric::inner::definition::BinaryFormatter formatter;
        const ::empiric::inner::log::Logger logger;
        const int starts = 5;
        std::set<std::string> names;
        for (int i = 0; i < starts; ++i) {
            inner::daemon::GraphPublisher publisher(logdir, events, formatter, logger);
            publisher.Publish(
                ::empiric::inner::definition::TextParser().Graph(
                    "node { name: \"n" + std::to_string(i) + "\" op: \"NoOp\" }"
                )
            );
            for (const auto& file : std::filesystem::directory_iterator(logdir / "graph")) {
                const std::string name = file.path().filename().string();
                if (names.insert(name).second) {
                    DOCTEST_CHECK(name == *names.rbegin());
                }
            }
            DOCTEST_CHECK(names.size() == static_cast<size_t>(i) + 1);
        }
        const std::vector<::empiric::inner::events::Tag> tags = events.Read(logdir);
        DOCTEST_REQUIRE(tags.size() == 1);
        DOCTEST_CHECK(tags[0].points == starts);
        DOCTEST_CHECK(tags[0].to == starts - 1);
        DOCTEST_CHECK(tags[0].disorder == 0);
    }

}
