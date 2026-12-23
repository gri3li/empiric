// A comparison of two tensors as empiric tensor diff prints it: the shape, the
// type and what differs, then a table of the columns:
//
//   shape   [1000 4]
//   type    float
//   differ  2 of 4 columns, 37 of 4000 values; atol 1e-08, rtol 1e-05
//
//   column  max      at   mean     rel      differ  nan
//   1       0.0031   417  2e-05    0.012    35      0
//   3       5e-06    12   1e-08    4.1e-05  2       0

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/components/table_printer.h"
#include "components/text_colorizer.h"
#include "tensor/diff.h"

namespace empiric {

class TensorDiffPrinter {
public:
    // The fields of a column, in the order of the table.
    static const std::vector<std::string> kFields;

    struct Options {
        double atol = 0; // the tolerances the tensors were compared with
        double rtol = 0;
        bool all = false; // every column, not only those that differ
        // Only the values of these fields, apart by a tab, without the lines
        // above the table and the header, for a script, never painted.
        std::vector<std::string> fields;
    };

    // Both must outlive the printer.
    TensorDiffPrinter(const TextColorizer& colorizer, const TablePrinter& table)
        : colorizer_(colorizer)
        , table_(table) {}

    // Prints `diff` to stdout.
    void Print(const tensor::Diff& diff, const Options& options) const;

private:
    // The lines above the table.
    std::string Head(const tensor::Diff& diff, const Options& options) const;

    const TextColorizer& colorizer_;
    const TablePrinter& table_;
};

} // namespace empiric
