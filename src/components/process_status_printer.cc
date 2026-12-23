#include "components/process_status_printer.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

namespace empiric {
namespace {

// The values of `fields` of `one`, apart by a tab.
std::string Line(const ProcessStatus& one, const std::vector<std::string>& fields) {
    std::string line;
    for (const std::string& field : fields) {
        const std::vector<std::string>& all = ProcessStatus::Fields(one.kind);
        const size_t at = std::find(all.begin(), all.end(), field) - all.begin();
        line += (line.empty() ? "" : "\t") + one.values[at];
    }
    return line;
}

// The width of the names of a block: the longest, samples, and a space.
constexpr size_t kNameWidth = 8;

} // namespace

std::string
ProcessStatusPrinter::BlockLine(const std::string& name, const std::string& value) const {
    // The label as is, the value painted, the state as a state, - faint.
    // Values are data: --field prints them, never painted (Line).
    TextColorizer::Role role = TextColorizer::Role::kValue;
    if (value == "-") {
        role = TextColorizer::Role::kNone;
    } else if (name == "state") {
        role = value == "up" ? TextColorizer::Role::kGood : TextColorizer::Role::kBad;
    }
    return colorizer_.Label(name, kNameWidth) + colorizer_.Colorize(role, value);
}

void ProcessStatusPrinter::Print(
    const std::vector<ProcessStatus>& all,
    const std::vector<std::string>& fields
) const {
    for (size_t i = 0; i < all.size(); ++i) {
        if (!fields.empty()) {
            std::printf("%s\n", Line(all[i], fields).c_str());
            continue;
        }
        if (i > 0) {
            std::printf("\n");
        }
        const std::vector<std::string>& names = ProcessStatus::Fields(all[i].kind);
        for (size_t f = 0; f < names.size(); ++f) {
            std::printf("%s\n", BlockLine(names[f], all[i].values[f]).c_str());
        }
    }
}

void ProcessStatusPrinter::PrintList(
    const std::vector<ProcessStatus>& all,
    const std::vector<std::string>& fields
) const {
    for (const ProcessStatus& one : all) {
        std::printf(
            "%s\n",
            Line(one, fields.empty() ? std::vector<std::string>{"graph"} : fields).c_str()
        );
    }
}

} // namespace empiric
