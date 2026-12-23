// empiric board inspect [-o field]... [--run run]... [--tag tag]...
// target|source: the tags of the events in the logdir of a graph, a line each,
// read from their files: all their points, not the sample of TensorBoard, and
// no board, nor HTTP. So a script, or an agent, sees what a run wrote:
//
//   run      tag    kind     points  steps  from  to    last      min       max       disorder
//   graph    -      graph    3       3      0     2     -         -         -         0
//   minutes  price  scalars  1440    1440   0     1439  94598.95  93000.48  95106.81  0
//
// steps are the steps apart: TensorBoard shows a point a step, so fewer steps
// than points are points it does not show. from and to are the least and the
// greatest step; last, min and max the values of a scalar, NaN left out of
// min and max; disorder the points whose step is below that of the point
// before, as a writer that starts again writes them. --field prints the values of
// fields, apart by a tab, without the header, for a script, never painted;
// --run and --tag keep those only. With --color, the table is painted by
// what each value is (inner::text::Colorizer).

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/board/inner/graph_reader.h"
#include "cmd/empiric/handlers/board/inner/tag_printer.h"
#include "cmd/empiric/handlers/board/inner/tag_reader.h"
#include "inner/events/reader.h"
#include "inner/mounts/registry.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"
#include "inner/text/table_printer.h"

namespace empiric::cmd::empiric::handlers::board {

inline CLI::App* Inspect(CLI::App& board, const ::empiric::inner::text::ColorMode& color_mode) {
    CLI::App* command = board.add_subcommand(
        "inspect",
        "Print the tags of the events of a graph, from their files: points, steps and values"
    );
    auto dir = std::make_shared<std::string>();
    auto fields = std::make_shared<std::vector<std::string>>();
    auto runs = std::make_shared<std::vector<std::string>>();
    auto tags = std::make_shared<std::vector<std::string>>();
    command
        ->add_option(
            "graph",
            *dir,
            "The target of a mount, or its source: a graph, whose <graph>.events it reads"
        )
        ->type_name("<target|source>")
        ->required();
    std::string names;
    for (const std::string& field : TagPrinter::kFields) {
        names += (names.empty() ? "" : ", ") + field;
    }
    command
        ->add_option(
            "-o,--field",
            *fields,
            "Print only the values of these fields, a line per tag: " + names
        )
        ->type_name("<field>")
        // One value a --field, so that the next argument is not a field; a,b as
        // a and b.
        ->allow_extra_args(false)
        ->delimiter(',')
        ->check(CLI::IsMember(TagPrinter::kFields).description(""));
    command->add_option("--run", *runs, "Keep the tags of this run only, such as graph")
        ->type_name("<run>")
        ->allow_extra_args(false);
    command->add_option("--tag", *tags, "Keep this tag only, such as loss")
        ->type_name("<tag>")
        ->allow_extra_args(false);
    command->callback([dir, fields, runs, tags, &color_mode] {
        const ::empiric::inner::mounts::Registry mounts;
        const GraphReader graphs(mounts);
        const ::empiric::inner::events::Reader events;
        const TagReader reader(graphs, events);
        const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
        const ::empiric::inner::text::TablePrinter table(colorizer);
        const TagPrinter printer(table);

        printer.Print(reader.Read(*dir, {.runs = *runs, .tags = *tags}), {.fields = *fields});
    });
    return command;
}

} // namespace empiric::cmd::empiric::handlers::board
