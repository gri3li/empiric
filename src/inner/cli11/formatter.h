// The layout of --help of empiric and empiricd, as docker's: "Usage:" first,
// short aliases of one letter, long names in one column, the notes of an
// option (repeatable, choices, default, env) in its description. From
// tensord (src/utils/cli11/formatter.h), with std in place of absl.

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#if CLI11_VERSION_MAJOR < 2 || (CLI11_VERSION_MAJOR == 2 && CLI11_VERSION_MINOR < 5)
#error "the Formatter needs CLI11 2.5 or newer, for long_option_alignment_ratio()"
#endif

namespace empiric::inner::cli11 {

    /**
 * @brief --help of every command: "Usage: ..." first, then the description,
 * with one blank line between; the rest (options, commands) as CLI11 makes
 * it, but with "Options:" instead of "OPTIONS:". The usage line has the
 * whole path, e.g. "empiric node run", however help() is called: command.help()
 * gives the same text as --help.
 *
 * Set it on the root before adding commands, so that they inherit it:
 *
 * @code
 * app.formatter(std::make_shared<empiric::inner::cli11::Formatter>());
 * @endcode
 *
 * A description of a command, an option or a positional is one sentence, as in
 * docker: capitalized, on one line, with no final period
 * (tests/cli-help-descriptions.test.sh checks them).
 */
    class Formatter : public CLI::Formatter {
      public:
        /**
     * @brief Group of options that work but are not listed in help. CLI11's own
     * way, an empty group, also drops the name of the option from its errors.
     */
        static constexpr char kHiddenGroup[] = "Hidden";

        /**
     * @brief The groups of commands of the root, as docker's: the commands used
     * most, then the groups of commands. A command of kCommon is one of a group
     * too, added to the root a second time by the same function: `empiric run`
     * is `empiric node run`; but `check` is of the root only. Commands of no
     * group are under "Commands:". CLI11 gives a new command its parent's group,
     * so the group of a command is set after its subcommands are added.
     */
        static constexpr char kCommon[] = "Common Commands";
        static constexpr char kManagement[] = "Management Commands";

        // Short aliases are one letter, so long names start right after "  -x, "
        // (column 6, the indent included). The left column fits a name with its
        // type; descriptions are not wrapped (CLI11 wraps at 65), like docker.
        Formatter() {
            column_width(kNameWidth);
            long_option_alignment_ratio(6.f / kNameWidth);
            right_column_width(10000);
            label("POSITIONALS", "Positionals"); // the title of their group only
            // In the usage line, as docker's: "Usage: empiric [OPTIONS] [COMMAND]".
            label("SUBCOMMAND", "COMMAND");
            label("SUBCOMMANDS", "COMMAND");
#if CLI11_VERSION_MAJOR > 2 || CLI11_VERSION_MINOR >= 7
            enable_option_defaults(false); // in the description, see make_option_desc
#endif
        }

        /**
     * @brief CLI11's type and the rest, without "(Env:NAME)" and " ..." and with
     * TEXT for a choice type "{a,b}": they go to the description, see make_option_desc.
     */
        /**
     * @brief The names without the value of a flag that takes one, "--debug"
     * of "--debug{full-health}": its type shows it, see make_option_opts.
     */
        std::string make_option_name(const CLI::Option* opt, bool positional) const override {
            std::string name = CLI::Formatter::make_option_name(opt, positional);
            for (size_t open = name.find('{'); open != std::string::npos; open = name.find('{')) {
                const size_t close = name.find('}', open);
                if (close == std::string::npos) {
                    break;
                }
                name.erase(open, close - open + 1);
            }

            return name;
        }

        std::string make_option_opts(const CLI::Option* opt) const override {
            std::string opts = CLI::Formatter::make_option_opts(opt);
            if (opt->get_expected_min() == 0 && !opt->get_type_name().empty()) {
                // A flag with a value after "=", such as --debug[=<mode>].
                return "[=" + opt->get_type_name() + "]";
            }
#if CLI11_VERSION_MAJOR == 2 && CLI11_VERSION_MINOR < 7
            // Before 2.7 there is no enable_option_defaults(false): the default
            // goes from here as it would not come.
            if (const std::string& value = opt->get_default_str(); !value.empty()) {
                const std::string tag = " [" + value + "] ";
                if (const size_t at = opts.find(tag); at != std::string::npos) {
                    opts.erase(at, tag.size());
                }
            }
#endif
            if (const std::string& env = opt->get_envname(); !env.empty()) {
                const std::string tag = " (" + get_label("Env") + ":" + env + ")";
                if (const size_t at = opts.find(tag); at != std::string::npos) {
                    opts.erase(at, tag.size());
                }
            }
            if (const std::string choices = Choices(opt); !choices.empty()) {
                const std::string tag = "{" + choices + "}";
                if (const size_t at = opts.find(tag); at != std::string::npos) {
                    opts.replace(at, tag.size(), get_label("TEXT"));
                }
            }
            if (Repeatable(opt)) {
                if (const size_t at = opts.find(" ..."); at != std::string::npos) {
                    opts.erase(at, 4);
                }
            }

            return opts;
        }

        /**
     * @brief The description, then whether it is repeatable, the choices, the default and the
     * environment variable, e.g. "the port of the server (default: 1561)": in
     * the name column
     * they made it too wide for the rest.
     */
        std::string make_option_desc(const CLI::Option* opt) const override {
            std::vector<std::string> notes;
            if (Repeatable(opt)) {
                notes.emplace_back("repeatable");
            }
            if (const std::string choices = Choices(opt); !choices.empty()) {
                notes.push_back("one of: " + Join(Split(choices, ','), ", "));
            }
            if (opt->get_type_size() != 0 && !opt->get_default_str().empty()) {
                notes.push_back("default: " + opt->get_default_str());
            }
            if (!opt->get_envname().empty()) {
                notes.push_back("env: " + opt->get_envname());
            }
            std::string desc = CLI::Formatter::make_option_desc(opt);
            if (!notes.empty()) {
                desc += (desc.empty() ? "(" : " (") + Join(notes, "; ") + ")";
            }

            return desc;
        }

        std::string make_help(
            const CLI::App* app,
            std::string name,
            CLI::AppFormatMode mode
        ) const override {
            if (mode == CLI::AppFormatMode::Sub) {
                return make_expanded(app, mode);
            }
            // CLI11 passes the path only for --help; build it from the parents.
            (void)name;
            std::string out = Trim(make_usage(app, Path(app)));
            const std::string label = get_label("Usage") + ":";
            if (out.compare(0, label.size(), label) != 0) {
                out = label + " " + out; // CLI11 adds the label only without a name
            }
            out += '\n';
            if (const std::string description = Trim(make_description(app)); !description.empty()) {
                out += "\n" + description + "\n";
            }

            return TrimLineEnds(
                out + make_positionals(app) + make_groups(app, mode) + make_subcommands(app, mode) +
                make_footer(app)
            );
        }

        /**
     * @brief The commands, a block per group, as CLI11 makes them, but with
     * kCommon first, whatever the order they were added in, and "Commands:"
     * for CLI11's default group, "SUBCOMMANDS". The other groups keep the
     * order of their first command.
     */
        std::string make_subcommands(const CLI::App* app, CLI::AppFormatMode mode) const override {
            std::string out;
            std::vector<std::string> groups;
            for (const CLI::App* command : app->get_subcommands({})) {
                const std::string& group = command->get_group();
                if (command->get_name().empty()) {
                    // An option group of CLI11, a command with no name: as CLI11.
                    if (!group.empty() && group.front() != '+') {
                        out += make_expanded(command, mode);
                    }
                    continue;
                }
                if (!group.empty() &&
                    std::find(groups.begin(), groups.end(), group) == groups.end()) {
                    groups.push_back(group);
                }
            }
            std::stable_partition(groups.begin(), groups.end(), [](const std::string& group) {
                return group == kCommon;
            });
            for (const std::string& group : groups) {
                out += "\n" + (group == "SUBCOMMANDS" ? std::string("Commands") : group) + ":\n";
                for (const CLI::App* command : app->get_subcommands([&group](const CLI::App* one) {
                         return one->get_group() == group;
                     })) {
                    if (command->get_name().empty()) {
                        continue;
                    }
                    out += mode == CLI::AppFormatMode::All
                        ? command->help(command->get_name(), CLI::AppFormatMode::Sub) + "\n"
                        : make_subcommand(command);
                }
            }

            return out;
        }

        /** @brief A block of options; CLI11's default group is titled "Options". */
        std::string make_group(
            std::string group,
            bool is_positional,
            std::vector<const CLI::Option*> opts
        ) const override {
            // "OPTIONS" is the group of options that are not given another one, -h
            // included.
            if (group == kHiddenGroup) {
                return "";
            }
            if (group == "OPTIONS") {
                group = "Options";
            }
            // -h and --version last: what a command does comes first.
            std::stable_partition(opts.begin(), opts.end(), [](const CLI::Option* opt) {
                return !opt->check_lname("help") && !opt->check_lname("version");
            });

            return CLI::Formatter::make_group(std::move(group), is_positional, std::move(opts));
        }

      private:
        static constexpr size_t kNameWidth = 34;

        // Whether the option can be given more than once and keeps every value.
        static bool Repeatable(const CLI::Option* opt) {
            return opt->get_type_size() != 0 &&
                (opt->get_multi_option_policy() == CLI::MultiOptionPolicy::TakeAll ||
                 opt->get_expected_max() == CLI::detail::expected_max_vector_size);
        }

        // "a,b" of an option with the type name "{a,b}" (a choice), else "".
        static std::string Choices(const CLI::Option* opt) {
            const std::string& type = opt->get_type_name();
            if (type.size() < 2 || type.front() != '{' || type.back() != '}') {
                return "";
            }

            return type.substr(1, type.size() - 2);
        }

        // "empiric node run": the names of the command and its parents, root first.
        static std::string Path(const CLI::App* app) {
            std::string path = app->get_name();
            for (const CLI::App* p = app->get_parent(); p != nullptr; p = p->get_parent()) {
                path.insert(0, p->get_name() + " ");
            }

            return path;
        }

        // The parts of `text` between the `separator`s.
        static std::vector<std::string> Split(const std::string& text, char separator) {
            std::vector<std::string> parts;
            size_t begin = 0;
            for (size_t end = text.find(separator); end != std::string::npos;
                 end = text.find(separator, begin)) {
                parts.push_back(text.substr(begin, end - begin));
                begin = end + 1;
            }
            parts.push_back(text.substr(begin));

            return parts;
        }

        // The `parts` with `separator` between them.
        static std::string Join(
            const std::vector<std::string>& parts,
            const std::string& separator
        ) {
            std::string text;
            for (size_t i = 0; i < parts.size(); ++i) {
                text += (i == 0 ? "" : separator) + parts[i];
            }

            return text;
        }

        // `text` without the spaces at the ends of its lines, which CLI11 leaves
        // after a description.
        static std::string TrimLineEnds(const std::string& text) {
            std::string out;
            size_t begin = 0;
            while (begin < text.size()) {
                size_t end = text.find('\n', begin);
                const bool last = end == std::string::npos;
                end = last ? text.size() : end;
                std::string line = text.substr(begin, end - begin);
                line.erase(line.find_last_not_of(' ') + 1);
                out += line;
                if (!last) {
                    out += '\n';
                }
                begin = end + 1;
            }

            return out;
        }

        // `text` without leading and trailing spaces and newlines.
        static std::string Trim(const std::string& text) {
            const size_t begin = text.find_first_not_of(" \n");
            if (begin == std::string::npos) {
                return "";
            }

            return text.substr(begin, text.find_last_not_of(" \n") - begin + 1);
        }
    };

}
