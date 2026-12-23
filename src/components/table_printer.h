// A table on stdout, as empiric tensor diff and board inspect print it: the
// header first, each column as wide as its widest value and two spaces apart,
// as docker ps does, the last one not padded.

#pragma once

#include <functional>
#include <string>
#include <vector>

#include "components/text_colorizer.h"

namespace empiric {

class TablePrinter {
public:
    // The role of `value` in the column of the header `name`.
    using RoleOf =
        std::function<TextColorizer::Role(const std::string& name, const std::string& value)>;

    // `colorizer` must outlive the printer.
    explicit TablePrinter(const TextColorizer& colorizer)
        : colorizer_(colorizer) {}

    // Prints `rows`, the header first, all of one size. The header is as it is;
    // each value is painted by `role_of`, once padded: the codes have no width.
    void Print(const std::vector<std::vector<std::string>>& rows, const RoleOf& role_of) const;

private:
    const TextColorizer& colorizer_;
};

} // namespace empiric
