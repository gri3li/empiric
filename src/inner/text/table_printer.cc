#include "inner/text/table_printer.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

namespace empiric::inner::text {

    void TablePrinter::Print(
        const std::vector<std::vector<std::string>>& rows,
        const RoleOf& role_of
    ) const {
        if (rows.empty()) {
            return;
        }
        const std::vector<std::string>& names = rows.front();
        std::vector<size_t> widths(names.size(), 0);
        for (const std::vector<std::string>& row : rows) {
            for (size_t i = 0; i < row.size(); ++i) {
                widths[i] = std::max(widths[i], row[i].size());
            }
        }
        for (size_t r = 0; r < rows.size(); ++r) {
            const std::vector<std::string>& row = rows[r];
            std::string line;
            for (size_t i = 0; i < row.size(); ++i) {
                line += r == 0 ? row[i] : colorizer_.Colorize(role_of(names[i], row[i]), row[i]);
                if (i + 1 < row.size()) {
                    line += std::string(widths[i] - row[i].size() + 2, ' ');
                }
            }
            std::printf("%s\n", line.c_str());
        }
    }

}
