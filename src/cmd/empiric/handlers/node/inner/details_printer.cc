#include "cmd/empiric/handlers/node/inner/details_printer.h"

#include <cstdio>
#include <string_view>
#include <utility>

namespace empiric::cmd::empiric::handlers::node {

    DetailsPrinter::DetailsPrinter(
        const TreeBuilder& builder,
        const OutputFormatter& outputs,
        const ::empiric::inner::text::Colorizer& colorizer,
        Options options
    )
        : builder_(builder)
        , outputs_(outputs)
        , colorizer_(colorizer)
        , options_(std::move(options)) {}

    void DetailsPrinter::Print(
        const Area& area,
        const std::string& name,
        const std::set<std::string>& fed
    ) {
        if (!options_.fields.empty()) {
            PrintValues(area, name, fed);

            return;
        }
        if (!first_) {
            std::printf("\n");
        }
        first_ = false;
        bool blank = false;
        if (options_.parts.empty()) {
            for (const std::string& field : Area::kFields) {
                // The file is the one given: --field file gives it, for a script.
                if (field == "file") {
                    continue;
                }
                std::printf("%s\n", Field(field, area.Value(name, field)).c_str());
            }
            blank = true;
        }
        for (const std::string& part : TreeBuilder::kParts) {
            if (!options_.parts.empty() && !options_.parts.contains(part)) {
                continue;
            }
            std::printf("%s%s\n", blank ? "\n" : "", part.c_str());
            blank = true;
            const std::vector<TreeBuilder::Line> lines =
                builder_.Build(area, part, name, fed, options_.depth);
            if (lines.empty()) {
                std::printf("%s\n", colorizer_.Colorize(Role::kNone, "-").c_str());
            }
            for (const TreeBuilder::Line& line : lines) {
                std::printf("%s\n", TreeLine(area, line).c_str());
            }
        }
    }

    void DetailsPrinter::PrintValues(
        const Area& area,
        const std::string& name,
        const std::set<std::string>& fed
    ) {
        std::vector<std::string> listed;
        if (options_.parts.empty()) {
            listed.push_back(name);
        }
        for (const std::string& part : TreeBuilder::kParts) {
            if (options_.parts.contains(part)) {
                for (const TreeBuilder::Line& line :
                     builder_.Build(area, part, name, fed, options_.depth)) {
                    listed.push_back(line.edge.node);
                }
            }
        }
        for (const std::string& one : listed) {
            const std::string text = area.Values(one, options_.fields);
            if (printed_.insert(area.File(one) + "\t" + text).second) {
                std::printf("%s\n", text.c_str());
            }
        }
    }

    // The label as is, the value painted, - faint; a comment of many lines a line
    // at a time, then indented (Indent).
    std::string DetailsPrinter::Field(const std::string& field, const std::string& value) const {
        const Role role = value == "-" ? Role::kNone : Role::kValue;
        std::string painted;
        size_t start = 0;
        for (size_t end = value.find('\n'); end != std::string::npos;
             end = value.find('\n', start)) {
            painted += colorizer_.Colorize(role, value.substr(start, end - start)) + "\n";
            start = end + 1;
        }

        return colorizer_.Label(field, 8) +
            Indent(painted + colorizer_.Colorize(role, value.substr(start)));
    }

    // With --color, the branches and marks faint, ^ too, the file a path; an output
    // after it, :1, a value. The trees keep these colors of their own, for now.
    std::string DetailsPrinter::TreeLine(const Area& area, const TreeBuilder::Line& line) const {
        const std::string& name = line.edge.node;
        const std::string text = colorizer_.Colorize(Role::kTree, line.lead + line.edge.before) +
            colorizer_.Colorize(Role::kPath, area.File(name)) +
            colorizer_.Colorize(Role::kValue, line.edge.after);
        if (line.again) {
            return text + " " + colorizer_.Colorize(Role::kTree, "(↑)");
        }
        std::string marks;
        if (line.fed) {
            marks += " " + colorizer_.Colorize(Role::kTree, "(fed)");
        }
        if (line.more) {
            marks += " " + colorizer_.Colorize(Role::kTree, "…");
        }

        return text + "  " + Summary(area, name) + marks;
    }

    std::string DetailsPrinter::Summary(const Area& area, const std::string& name) const {
        if (!area.Has(name)) {
            return colorizer_.Colorize(Role::kNone, "no such node");
        }
        const tensorflow::NodeDef& node = area.Node(name);
        std::string text = colorizer_.Colorize(Role::kOp, node.op());
        for (const auto& [role, part] :
             {std::pair{Role::kType, outputs_.Type(node)},
              std::pair{Role::kValue, outputs_.Shape(node)}}) {
            if (!part.empty()) {
                text += " " + colorizer_.Colorize(role, part);
            }
        }

        return text;
    }

    std::string DetailsPrinter::Indent(const std::string& value) {
        std::string text;
        size_t start = 0;
        for (size_t end = value.find('\n'); end != std::string::npos;
             end = value.find('\n', start)) {
            text += value.substr(start, end - start) + "\n";
            start = end + 1;
            if (start < value.size() && value[start] != '\n') {
                text += std::string(8, ' ');
            }
        }

        return text + value.substr(start);
    }

}
