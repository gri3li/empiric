// The tags of the events of a graph as empiric board inspect prints them: a
// table, a line a tag:
//
//   run    tag   kind     points  steps  from  to  last  min   max  disorder
//   train  loss  scalars  5       3      0     2   3     0.25  3    1

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/components/table_printer.h"
#include "events/read.h"

namespace empiric {

class BoardTagPrinter {
public:
    // The fields of a tag, in the order of the table.
    static const std::vector<std::string> kFields;

    struct Options {
        // Only the values of these fields, apart by a tab, without the header,
        // for a script, never painted.
        std::vector<std::string> fields;
    };

    // `table` must outlive the printer.
    explicit BoardTagPrinter(const TablePrinter& table)
        : table_(table) {}

    // Prints `tags` to stdout.
    void Print(const std::vector<events::Tag>& tags, const Options& options) const;

private:
    const TablePrinter& table_;
};

} // namespace empiric
