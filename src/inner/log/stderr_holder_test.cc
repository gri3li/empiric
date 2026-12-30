#include <string>

#include "inner/log/stderr_holder.h"
#include "unit.h"

namespace empiric::inner::log {

    DOCTEST_TEST_CASE("StderrHolder::Rest: all but the note on oneDNN") {
        const std::string header =
            "WARNING: All log messages before absl::InitializeLog() is called are written to "
            "STDERR\n";
        const std::string note =
            "I0000 00:00:1798619683.859131    3273 port.cc:153] oneDNN custom operations are on. "
            "You may see slightly different numerical results.\n";
        const std::string other = "W0000 00:00:1798640169.488213       8 port.cc:148] another\n";
        DOCTEST_CHECK(StderrHolder::Rest("").empty());
        DOCTEST_CHECK(StderrHolder::Rest(header + note).empty());
        std::string held = header;
        held.append(note).append(other);
        DOCTEST_CHECK(StderrHolder::Rest(held) == header + other);
        DOCTEST_CHECK(StderrHolder::Rest("of a library\n" + note) == "of a library\n");
    }

}
