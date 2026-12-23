#include "cmd/empiric/components/node_details_printer.h"

#include <cstdio>
#include <string_view>
#include <utility>

#include "walk/walk.h"

namespace empiric {
namespace {

using Role = TextColorizer::Role;

// A value of many lines, a comment, under the column of the values of the
// block: each line past the first after 8 spaces, an empty one empty.
std::string Indent(const std::string& value) {
    std::string text;
    size_t start = 0;
    for (size_t end = value.find('\n'); end != std::string::npos; end = value.find('\n', start)) {
        text += value.substr(start, end - start) + "\n";
        start = end + 1;
        if (start < value.size() && value[start] != '\n') {
            text += std::string(8, ' ');
        }
    }
    return text + value.substr(start);
}

} // namespace

NodeDetailsPrinter::NodeDetailsPrinter(
    const NodeTreeBuilder& builder,
    const TextColorizer& colorizer,
    Options options
)
    : builder_(builder)
    , colorizer_(colorizer)
    , options_(std::move(options)) {}

void NodeDetailsPrinter::Print(
    const NodeArea& area,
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
        for (const std::string& field : NodeArea::kFields) {
            // The file is the one given: --field file gives it, for a script.
            if (field == "file") {
                continue;
            }
            std::printf("%s\n", Field(field, area.Value(name, field)).c_str());
        }
        blank = true;
    }
    for (const std::string& part : NodeTreeBuilder::kParts) {
        if (!options_.parts.empty() && !options_.parts.contains(part)) {
            continue;
        }
        std::printf("%s%s\n", blank ? "\n" : "", part.c_str());
        blank = true;
        const std::vector<NodeTreeBuilder::Line> lines =
            builder_.Build(area, part, name, fed, options_.depth);
        if (lines.empty()) {
            std::printf("%s\n", colorizer_.Colorize(Role::kNone, "-").c_str());
        }
        for (const NodeTreeBuilder::Line& line : lines) {
            std::printf("%s\n", TreeLine(area, line).c_str());
        }
    }
}

void NodeDetailsPrinter::PrintValues(
    const NodeArea& area,
    const std::string& name,
    const std::set<std::string>& fed
) {
    std::vector<std::string> listed;
    if (options_.parts.empty()) {
        listed.push_back(name);
    }
    for (const std::string& part : NodeTreeBuilder::kParts) {
        if (options_.parts.contains(part)) {
            for (const NodeTreeBuilder::Line& line :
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
std::string NodeDetailsPrinter::Field(const std::string& field, const std::string& value) const {
    const Role role = value == "-" ? Role::kNone : Role::kValue;
    std::string painted;
    size_t start = 0;
    for (size_t end = value.find('\n'); end != std::string::npos; end = value.find('\n', start)) {
        painted += colorizer_.Colorize(role, value.substr(start, end - start)) + "\n";
        start = end + 1;
    }
    return colorizer_.Label(field, 8) +
        Indent(painted + colorizer_.Colorize(role, value.substr(start)));
}

// With --color, the branches and marks faint, ^ too, the file a path; an output
// after it, :1, a value. The trees keep these colors of their own, for now.
std::string
NodeDetailsPrinter::TreeLine(const NodeArea& area, const NodeTreeBuilder::Line& line) const {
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

std::string NodeDetailsPrinter::Summary(const NodeArea& area, const std::string& name) const {
    const tensorflow::NodeDef& node = area.Node(name);
    std::string text = colorizer_.Colorize(Role::kOp, node.op());
    for (const auto& [role, part] :
         {std::pair{Role::kType, walk::TypeOf(node)},
          std::pair{Role::kValue, walk::ShapeOf(node)}}) {
        if (!part.empty()) {
            text += " " + colorizer_.Colorize(role, part);
        }
    }
    return text;
}

} // namespace empiric
