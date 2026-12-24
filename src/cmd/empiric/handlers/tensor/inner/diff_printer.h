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

#include "inner/tensor/diff.h"
#include "inner/text/colorizer.h"
#include "inner/text/table_printer.h"

namespace empiric::cmd::empiric::handlers::tensor {

    class DiffPrinter {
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
        DiffPrinter(
            const ::empiric::inner::text::Colorizer& colorizer,
            const ::empiric::inner::text::TablePrinter& table
        )
            : colorizer_(colorizer)
            , table_(table) {}

        // Prints `diff` to stdout.
        void Print(const ::empiric::inner::tensor::Diff& diff, const Options& options) const;

      private:
        // A number, short: 0.0031, 5e-06, inf, nan.
        static std::string Number(double value);

        // The value of `field` of `column`, "-" for none.
        static std::string Value(
            const ::empiric::inner::tensor::Column& column,
            const std::string& field
        );

        // The role of a value of `field` in the table: a value, but a count of values
        // that differ, red, and -, faint.
        static ::empiric::inner::text::Colorizer::Role RoleOf(
            const std::string& field,
            const std::string& value
        );

        // A type as TensorFlow names it: float, int32.
        static std::string TypeName(TF_DataType type);

        // The lines above the table.
        std::string Head(const ::empiric::inner::tensor::Diff& diff, const Options& options) const;

        const ::empiric::inner::text::Colorizer& colorizer_;
        const ::empiric::inner::text::TablePrinter& table_;
    };

}
