#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

#include "cmd/empiric/router.h"
#include "cmd/empiric/unit_client.h"
#include "unit.h"

namespace empiric::cmd::empiric {

    using empiricd::UnitMount;

    static std::vector<std::string> Lines(const std::string& text) {
        std::vector<std::string> lines;
        std::istringstream in(text);
        for (std::string line; std::getline(in, line);) {
            lines.push_back(line);
        }

        return lines;
    }

    // The names of the commands under `heading` of a help, with spaces between; of
    // every heading for "".
    static std::string Commands(const std::string& help, const std::string& heading = "") {
        std::string names;
        bool on = false;
        for (const std::string& line : Lines(help)) {
            if (line.ends_with("Commands:")) {
                on = heading.empty() || line == heading;
            } else if (line.empty()) {
                on = false;
            } else if (on && line.starts_with("  ") && std::islower(line[2])) {
                names += (names.empty() ? "" : " ") +
                    line.substr(2, line.find_first_of(" ,", 2) - 2);
            }
        }

        return names;
    }

    // Every help of empiric: of the root, of each group and of each of its commands.
    class Helps {
      public:
        Helps()
            : client_(UnitMount::Data("mul.pbtxt")) {
            Add({});
            std::istringstream groups(Commands(all_[0].text));
            for (std::string group; groups >> group;) {
                const std::string help = Add({group});
                std::istringstream commands(Commands(help));
                for (std::string command; commands >> command;) {
                    Add({group, command});
                }
            }
        }

        struct Help {
            std::vector<std::string> path; // node, run
            std::string text;
        };

        const std::vector<Help>& all() const { return all_; }

        const std::string& Of(const std::vector<std::string>& path) const {
            for (const Help& help : all_) {
                if (help.path == path) {
                    return help.text;
                }
            }
            throw std::runtime_error("no such help");
        }

      private:
        std::string Add(const std::vector<std::string>& path) {
            std::vector<std::string> args = path;
            args.emplace_back("--help");
            const UnitClient::Result result = client_.Run(args);
            DOCTEST_CHECK(result.code == 0);
            all_.push_back({path, result.out});

            return result.out;
        }

        UnitClient client_;
        std::vector<Help> all_;
    };

    static std::string Joined(const std::vector<std::string>& path) {
        std::string text = "empiric";
        for (const std::string& part : path) {
            text += " " + part;
        }

        return text;
    }

    DOCTEST_TEST_CASE("Router: the commands, by use, and their help") {
        const Helps helps;
        const std::string& root = helps.Of({});
        DOCTEST_CHECK(root.starts_with("Usage: empiric [OPTIONS] [COMMAND]\n"));
        DOCTEST_CHECK(Commands(root, "Common Commands:") == "show mk ch rm check");
        DOCTEST_CHECK(Commands(root, "Management Commands:") == "node fn mount board op tensor");
        DOCTEST_CHECK(root.find("Common Commands:") < root.find("Management Commands:"));
        DOCTEST_CHECK(Commands(helps.Of({"node"}), "Commands:") == "run show mk ch rm");
        DOCTEST_CHECK(Commands(helps.Of({"mount"}), "Commands:") == "up down show ls");
        // A common command is the one of node.
        for (const std::string command : {"show", "mk", "ch", "rm"}) {
            std::string node = helps.Of({"node", command});
            const std::string usage = "empiric node ";
            node.replace(node.find(usage), usage.size(), "empiric ");
            DOCTEST_CHECK(helps.Of({command}) == node);
        }
        const std::string& run = helps.Of({"node", "run"});
        DOCTEST_CHECK(run.starts_with("Usage: empiric node run [OPTIONS] node\n"));
        DOCTEST_CHECK(run.find("\nPositionals:\n") != std::string::npos);
        DOCTEST_CHECK(run.find("\n  -i, --input <name>=<value> ") != std::string::npos);
        DOCTEST_CHECK(run.find("(repeatable)") != std::string::npos);
        DOCTEST_CHECK(run.find("--debug[=<mode>]") != std::string::npos);
    }

    // On one line, from a capital letter, with no period at the end; what the layout
    // adds in brackets aside.
    DOCTEST_TEST_CASE("Router: each description of a help is a sentence") {
        const Helps helps;
        static const std::regex notes(R"( \([^()]*\)$)");
        for (const Helps::Help& help : helps.all()) {
            const std::vector<std::string> lines = Lines(help.text);
            DOCTEST_REQUIRE(lines.size() > 3);
            for (size_t i = 2; i < lines.size(); ++i) {
                const std::string& line = lines[i];
                if (i > 2 && !line.starts_with("  ")) {
                    DOCTEST_CHECK_FALSE(line.ends_with(' '));
                    continue;
                }
                const std::string what = Joined(help.path) + ": " + line;
                DOCTEST_CAPTURE(what);
                DOCTEST_CHECK_FALSE(line.starts_with("                    "));
                const std::string text = std::regex_replace(
                    i == 2 ? line : line.substr(std::min<size_t>(line.size(), 34)),
                    notes,
                    ""
                );
                DOCTEST_REQUIRE_FALSE(text.empty());
                DOCTEST_CHECK(std::isupper(static_cast<unsigned char>(text[0])));
                DOCTEST_CHECK_FALSE(text.ends_with('.'));
                DOCTEST_CHECK_FALSE(text.ends_with(' '));
            }
        }
    }

    // docs/commands/<group>.md has "## <group> <command>" for each command, and names
    // each long option.
    DOCTEST_TEST_CASE("Router: every command and option is in docs/commands/") {
        const auto read = [](const std::string& name) {
            std::ifstream in("docs/commands/" + name + ".md");

            return std::string(std::istreambuf_iterator<char>(in), {});
        };
        const std::string index = read("README");
        const Helps helps;
        static const std::regex option("--[a-z][a-z-]*");
        for (const Helps::Help& help : helps.all()) {
            if (help.path.size() == 1 && Commands(help.text).empty()) {
                continue; // one of the root: its group has it, and check is alone
            }
            const std::string name = Joined(help.path);
            DOCTEST_CAPTURE(name);
            const std::string group = help.path.empty() ? "README" : help.path[0];
            const std::string docs = read(group);
            DOCTEST_REQUIRE_FALSE(docs.empty());
            if (help.path.size() == 1) {
                DOCTEST_CHECK(index.find("](" + group + ".md)") != std::string::npos);
            }
            if (help.path.size() == 2) {
                const std::string heading = "\n## " + group + " " + help.path[1] + "\n";
                DOCTEST_CHECK(docs.find(heading) != std::string::npos);
            }
            bool on = false;
            for (const std::string& line : Lines(help.text)) {
                if (!line.empty() && line[0] != ' ') {
                    on = line == "Options:";
                }
                std::smatch found;
                const std::string head = line.substr(0, 34);
                if (!on || !line.starts_with("  ") || !std::regex_search(head, found, option)) {
                    continue;
                }
                const std::string flag = found.str();
                DOCTEST_CAPTURE(flag);
                DOCTEST_CHECK((
                    flag == "--help" || flag == "--version" || docs.find(flag) != std::string::npos
                ));
            }
        }
    }

    DOCTEST_TEST_CASE("Router: a name that is not a command is refused with 2") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        const std::vector<std::vector<std::string>> lines = {
            {"run", "nodes/y.pbtxt"}, // of node only
            {"set", "nodes/y.pbtxt"},
            {"node", "set", "nodes/y.pbtxt"},
            {"mount", "status", "/mnt"},
            {"board", "status", "/mnt"},
            {"op", "ls"},
        };
        for (const std::vector<std::string>& line : lines) {
            const std::string what = Joined(line);
            DOCTEST_CAPTURE(what);
            const UnitClient::Result result = client.Run(line);
            DOCTEST_CHECK(result.code == 2);
            DOCTEST_CHECK(result.err.find("not expected: ") != std::string::npos);
        }
        // A group alone prints its help.
        const UnitClient::Result group = client.Run({"node"});
        DOCTEST_CHECK(group.code == 0);
        DOCTEST_CHECK(group.out == client.Run({"node", "--help"}).out);
        DOCTEST_CHECK(client.Run({"show", "--field", "op", "nodes/y.pbtxt"}).out == "Mul\n");
    }

    DOCTEST_TEST_CASE("Router: --color of node show, and what is data stays plain") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        const auto p = [](const std::string& code, const std::string& text) {
            std::string painted = "\033[";
            return painted.append(code).append("m").append(text).append("\033[0m");
        };
        const std::string out = client.Run({"node", "show", "--color", "nodes/y.pbtxt"}).out;
        DOCTEST_CHECK(out.starts_with(
            "name    " + p("94", "y") + "\nop      " + p("94", "Mul") + "\ntype    " +
            p("94", "float") + "\nshape   " + p("2", "-") + "\ndevice  " + p("2", "-") +
            "\n\ninputs\n" + p("2", "├─ ") + p("34", "nodes/x.pbtxt") + "  " +
            p("35", "Placeholder") + " " + p("36", "float") + "\n"
        ));
        DOCTEST_CHECK(
            client.Run({"node", "show", "--color", "--inputs", "--input", "x", "nodes/y.pbtxt"})
                .out.find(p("36", "float") + " " + p("2", "(fed)")) != std::string::npos
        );
        DOCTEST_CHECK(
            client.Run({"node", "show", "--color", "--field", "name,op", "nodes/y.pbtxt"}).out ==
            "y\tMul\n"
        );
        DOCTEST_CHECK(client.Run({"op", "show", "--color", "--raw", "AddN"})
                          .out.starts_with("name: \"AddN\"\n"));
        DOCTEST_CHECK(
            client.Run({"op", "show", "--color", "matmul"}).err ==
            p("31", "empiric error: no op matmul in TensorFlow") + "\n" +
                p("36", "hint: did you mean MatMul?") + "\n"
        );
    }

}
