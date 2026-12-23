#include "cmd/empiric/board/inner/board_tag_printer.h"

#include <charconv>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "components/text_colorizer.h"

namespace empiric {
namespace {

// A value as the shortest text that reads back as it, of float32 for a
// scalar of float32: 94598.95, nan.
std::string Number(double value, bool single) {
    if (std::isnan(value)) {
        return "nan";
    }
    char text[64];
    const std::to_chars_result result = single
        ? std::to_chars(text, text + sizeof(text), static_cast<float>(value))
        : std::to_chars(text, text + sizeof(text), value);
    return std::string(text, result.ptr);
}

// The value of `field` of `tag`, "-" for none.
std::string Value(const events::Tag& tag, const std::string& field) {
    if (field == "run") {
        return tag.run;
    }
    if (field == "tag") {
        return tag.tag.empty() ? "-" : tag.tag;
    }
    if (field == "kind") {
        return tag.kind;
    }
    if (field == "points") {
        return std::to_string(tag.points);
    }
    if (field == "steps") {
        return std::to_string(tag.steps);
    }
    if (field == "from") {
        return std::to_string(tag.from);
    }
    if (field == "to") {
        return std::to_string(tag.to);
    }
    if (field == "disorder") {
        return std::to_string(tag.disorder);
    }
    if (!tag.scalar) {
        return "-";
    }
    const double value = field == "last" ? tag.last : field == "min" ? tag.min : tag.max;
    return Number(value, tag.single);
}

// The role of a value of `field` in the table: a value, but a disorder, red,
// and -, faint.
TextColorizer::Role RoleOf(const std::string& field, const std::string& value) {
    if (value == "-") {
        return TextColorizer::Role::kNone;
    }
    if (field == "disorder" && value != "0") {
        return TextColorizer::Role::kBad;
    }
    return TextColorizer::Role::kValue;
}

} // namespace

const std::vector<std::string> BoardTagPrinter::kFields =
    {"run", "tag", "kind", "points", "steps", "from", "to", "last", "min", "max", "disorder"};

void BoardTagPrinter::Print(const std::vector<events::Tag>& tags, const Options& options) const {
    const bool table = options.fields.empty();
    const std::vector<std::string>& names = table ? kFields : options.fields;
    std::vector<std::vector<std::string>> rows;
    if (table) {
        rows.push_back(kFields);
    }
    for (const events::Tag& tag : tags) {
        std::vector<std::string> row;
        row.reserve(names.size());
        for (const std::string& field : names) {
            row.push_back(Value(tag, field));
        }
        rows.push_back(std::move(row));
    }
    if (table) {
        table_.Print(rows, RoleOf);
        return;
    }
    for (const std::vector<std::string>& row : rows) {
        std::string line;
        for (const std::string& value : row) {
            line += (line.empty() ? "" : "\t") + value;
        }
        std::printf("%s\n", line.c_str());
    }
}

} // namespace empiric
