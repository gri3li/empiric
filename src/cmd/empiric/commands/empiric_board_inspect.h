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
// what each value is (src/lib/style).

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include "boards/boards.h"
#include "events/read.h"
#include "style/style.h"

namespace empiric {

// What only empiric board inspect uses.
namespace board_inspect {

// The fields of a tag, in the order of the table.
inline const std::vector<std::string> kFields =
    {"run", "tag", "kind", "points", "steps", "from", "to", "last", "min", "max", "disorder"};

// A value as the shortest text that reads back as it, of float32 for a
// scalar of float32: 94598.95, nan.
inline std::string Number(double value, bool single) {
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
inline std::string Value(const events::Tag& tag, const std::string& field) {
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
inline style::Role RoleOf(const std::string& field, const std::string& value) {
    if (value == "-") {
        return style::Role::kNone;
    }
    if (field == "disorder" && value != "0") {
        return style::Role::kBad;
    }
    return style::Role::kValue;
}

// Prints `rows`, the header first, each column as wide as its widest value
// and two spaces apart, as docker ps does; the last column is not padded.
// With --color, the header, the labels of the columns, is as it is, and each
// value is painted by RoleOf(), once padded: the codes have no width.
inline void Table(const std::vector<std::vector<std::string>>& rows) {
    std::vector<size_t> widths(kFields.size(), 0);
    for (const std::vector<std::string>& row : rows) {
        for (size_t i = 0; i < row.size(); ++i) {
            widths[i] = std::max(widths[i], row[i].size());
        }
    }
    for (size_t r = 0; r < rows.size(); ++r) {
        const std::vector<std::string>& row = rows[r];
        std::string line;
        for (size_t i = 0; i < row.size(); ++i) {
            line += r == 0 ? row[i]
                           : style::Paint(style::Stream::kOut, RoleOf(kFields[i], row[i]), row[i]);
            if (i + 1 < row.size()) {
                line += std::string(widths[i] - row[i].size() + 2, ' ');
            }
        }
        std::printf("%s\n", line.c_str());
    }
}

} // namespace board_inspect

inline CLI::App* EmpiricBoardInspect(CLI::App& board) {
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
    for (const std::string& field : board_inspect::kFields) {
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
        ->check(CLI::IsMember(board_inspect::kFields).description(""));
    command->add_option("--run", *runs, "Keep the tags of this run only, such as graph")
        ->type_name("<run>")
        ->allow_extra_args(false);
    command->add_option("--tag", *tags, "Keep this tag only, such as loss")
        ->type_name("<tag>")
        ->allow_extra_args(false);
    command->callback([dir, fields, runs, tags] {
        namespace fs = std::filesystem;
        const std::string logdir = boards::LogdirOf(*dir);
        std::error_code error;
        if (!fs::is_directory(logdir, error)) {
            throw std::runtime_error(
                logdir + ": no events; empiricd and the summary ops write them"
            );
        }
        const auto kept = [&](const std::vector<std::string>& wanted, const std::string& value) {
            return wanted.empty() || std::find(wanted.begin(), wanted.end(), value) != wanted.end();
        };
        std::vector<events::Tag> shown;
        for (events::Tag& tag : events::Tags(logdir)) {
            if (kept(*runs, tag.run) && kept(*tags, tag.tag)) {
                shown.push_back(std::move(tag));
            }
        }
        if (shown.empty() && (!runs->empty() || !tags->empty())) {
            throw std::runtime_error(
                logdir + ": no tag of --run and --tag; empiric board inspect " + *dir +
                " lists them"
            );
        }
        std::vector<std::vector<std::string>> rows;
        if (fields->empty()) {
            rows.push_back(board_inspect::kFields);
        }
        const std::vector<std::string>& columns =
            fields->empty() ? board_inspect::kFields : *fields;
        for (const events::Tag& tag : shown) {
            std::vector<std::string> row;
            row.reserve(columns.size());
            for (const std::string& field : columns) {
                row.push_back(board_inspect::Value(tag, field));
            }
            rows.push_back(std::move(row));
        }
        if (fields->empty()) {
            board_inspect::Table(rows);
            return;
        }
        for (const std::vector<std::string>& row : rows) {
            std::string line;
            for (const std::string& value : row) {
                line += (line.empty() ? "" : "\t") + value;
            }
            std::printf("%s\n", line.c_str());
        }
    });
    return command;
}

} // namespace empiric
