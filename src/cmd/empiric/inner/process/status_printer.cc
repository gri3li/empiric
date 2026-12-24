#include "cmd/empiric/inner/process/status_printer.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

namespace empiric::cmd::empiric::inner::process {

    std::string StatusPrinter::BlockLine(const std::string& name, const std::string& value) const {
        // The label as is, the value painted, the state as a state, - faint.
        // Values are data: --field prints them, never painted (Line).
        ::empiric::inner::text::Colorizer::Role role =
            ::empiric::inner::text::Colorizer::Role::kValue;
        if (value == "-") {
            role = ::empiric::inner::text::Colorizer::Role::kNone;
        } else if (name == "state") {
            role = value == "up" ? ::empiric::inner::text::Colorizer::Role::kGood
                                 : ::empiric::inner::text::Colorizer::Role::kBad;
        }

        return colorizer_.Label(name, kNameWidth) + colorizer_.Colorize(role, value);
    }

    void StatusPrinter::Print(
        const std::vector<Status>& all,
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
            const std::vector<std::string>& names = Status::Fields(all[i].kind);
            for (size_t f = 0; f < names.size(); ++f) {
                std::printf("%s\n", BlockLine(names[f], all[i].values[f]).c_str());
            }
        }
    }

    void StatusPrinter::PrintList(
        const std::vector<Status>& all,
        const std::vector<std::string>& fields
    ) const {
        for (const Status& one : all) {
            std::printf(
                "%s\n",
                Line(one, fields.empty() ? std::vector<std::string>{"graph"} : fields).c_str()
            );
        }
    }

    std::string StatusPrinter::Line(const Status& one, const std::vector<std::string>& fields) {
        std::string line;
        for (const std::string& field : fields) {
            const std::vector<std::string>& all = Status::Fields(one.kind);
            const size_t at = std::find(all.begin(), all.end(), field) - all.begin();
            line += (line.empty() ? "" : "\t") + one.values[at];
        }

        return line;
    }

}
