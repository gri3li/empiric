// The tags of the events of a graph as empiric board inspect prints them: a
// table, a line a tag:
//
//   run    tag   kind     points  steps  from  to  last  min   max  disorder
//   train  loss  scalars  5       3      0     2   3     0.25  3    1

#pragma once

#include <string>
#include <vector>

#include "inner/events/tag.h"
#include "inner/text/table_printer.h"

namespace empiric::cmd::empiric::handlers::board {

    class TagPrinter {
      public:
        // The fields of a tag, in the order of the table.
        static const std::vector<std::string> kFields;

        struct Options {
            // Only the values of these fields, apart by a tab, without the header,
            // for a script, never painted.
            std::vector<std::string> fields;
        };

        // `table` must outlive the printer.
        explicit TagPrinter(const ::empiric::inner::text::TablePrinter& table)
            : table_(table) {}

        // Prints `tags` to stdout.
        void Print(
            const std::vector<::empiric::inner::events::Tag>& tags,
            const Options& options
        ) const;

      private:
        // A value as the shortest text that reads back as it, of float32 for a
        // scalar of float32: 94598.95, nan.
        static std::string Number(double value, bool single);

        // The value of `field` of `tag`, "-" for none.
        static std::string Value(
            const ::empiric::inner::events::Tag& tag,
            const std::string& field
        );

        // The role of a value of `field` in the table: a value, but a disorder, red,
        // and -, faint.
        static ::empiric::inner::text::Colorizer::Role RoleOf(
            const std::string& field,
            const std::string& value
        );

        const ::empiric::inner::text::TablePrinter& table_;
    };

}
