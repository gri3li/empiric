// empiric tensor diff [--atol x] [--rtol x] [--axis n] [-a] [-o field]... a b:
// two tensors in files of .npy or .pb compared a column at a time, b the
// reference, as numpy.isclose(a, b) compares them:
//
//   shape   [1000 4]
//   type    float
//   differ  2 of 4 columns, 37 of 4000 values; atol 1e-08, rtol 1e-05
//
//   column  max      at   mean     rel      differ  nan
//   1       0.0031   417  2e-05    0.012    35      0
//   3       5e-06    12   1e-08    4.1e-05  2       0
//
// max is the greatest |a - b| of the column and at where it is, in the axes
// but the column; mean the mean |a - b|; rel the greatest |a - b| / |b|;
// differ the values not close; nan those NaN in one file only. The columns are
// those that differ, every one with --all. --field prints the values of
// fields, apart by a tab, without the header, for a script, never painted.
//
// It exits as cmp(1): 0 for tensors that are close, 1 for ones that differ,
// 2 for trouble, such as shapes that differ or a file it cannot read.

#pragma once

#include <CLI/CLI.hpp>
#include <cmath>
#include <cstdio>
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../exit.h"
#include "log/log.h"
#include "style/style.h"
#include "tensor/diff.h"
#include "tensor/file.h"
#include "tensorflow/core/framework/types.h"

namespace empiric {

// What only empiric tensor diff uses.
namespace tensor_diff {

// The fields of a column, in the order of the table.
inline const std::vector<std::string> kFields =
    {"column", "max", "at", "mean", "rel", "differ", "nan"};

// A number, short: 0.0031, 5e-06, inf, nan.
inline std::string Number(double value) {
    if (std::isnan(value)) {
        return "nan";
    }
    char text[32];
    std::snprintf(text, sizeof(text), "%.3g", value);
    return text;
}

// The value of `field` of `column`, "-" for none.
inline std::string Value(const tensor::Column& column, const std::string& field) {
    if (field == "column") {
        return std::to_string(column.index);
    }
    if (field == "max") {
        return Number(column.max);
    }
    if (field == "at") {
        if (column.at.empty()) {
            return "-"; // no difference, or a scalar
        }
        if (column.at.size() == 1) {
            return std::to_string(column.at[0]);
        }
        std::string text = "[";
        for (size_t i = 0; i < column.at.size(); ++i) {
            text += (i > 0 ? " " : "") + std::to_string(column.at[i]);
        }
        return text + "]";
    }
    if (field == "mean") {
        return std::isnan(column.mean) ? "-" : Number(column.mean);
    }
    if (field == "rel") {
        return Number(column.rel);
    }
    if (field == "differ") {
        return std::to_string(column.differ);
    }
    return std::to_string(column.nan);
}

// The role of a value of `field` in the table: a value, but a count of values
// that differ, red, and -, faint.
inline style::Role RoleOf(const std::string& field, const std::string& value) {
    if (value == "-") {
        return style::Role::kNone;
    }
    if ((field == "differ" || field == "nan") && value != "0") {
        return style::Role::kBad;
    }
    return style::Role::kValue;
}

// A type as TensorFlow names it: float, int32.
inline std::string TypeName(TF_DataType type) {
    return tensorflow::DataTypeString(static_cast<tensorflow::DataType>(type));
}

// The lines above the table: the shape, the type, what differs.
inline std::string Head(const tensor::Diff& diff, double atol, double rtol) {
    std::string shape = "[";
    for (size_t i = 0; i < diff.shape.size(); ++i) {
        shape += (i > 0 ? " " : "") + std::to_string(diff.shape[i]);
    }
    shape += "]";
    std::string type = TypeName(diff.a_type);
    if (diff.b_type != diff.a_type) {
        type += " and " + TypeName(diff.b_type);
    }
    size_t differing = 0;
    for (const tensor::Column& column : diff.columns) {
        differing += column.differ > 0 ? 1 : 0;
    }
    const std::string counts = std::to_string(differing) + " of " +
        std::to_string(diff.columns.size()) + " columns, " + std::to_string(diff.differ) + " of " +
        std::to_string(diff.values) + " values";
    const auto paint = [](style::Role role, const std::string& text) {
        return style::Paint(style::Stream::kOut, role, text);
    };
    return style::Label("shape", 8) + paint(style::Role::kValue, shape) + "\n" +
        style::Label("type", 8) + paint(style::Role::kValue, type) + "\n" +
        style::Label("differ", 8) +
        paint(diff.differ > 0 ? style::Role::kBad : style::Role::kGood, counts) + "; atol " +
        Number(atol) + ", rtol " + Number(rtol) + "\n";
}

// Prints `rows`, the header first, each column as wide as its widest value
// and two spaces apart; the last column is not padded. With --color, each
// value is painted by RoleOf(), once padded.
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

} // namespace tensor_diff

inline CLI::App* EmpiricTensorDiff(CLI::App& group) {
    CLI::App* command = group.add_subcommand(
        "diff",
        "Compare two tensors in files a column at a time, as numpy.isclose; exit 1 if they differ"
    );
    auto a = std::make_shared<std::string>();
    auto b = std::make_shared<std::string>();
    auto atol = std::make_shared<double>(1e-8);
    auto rtol = std::make_shared<double>(1e-5);
    auto axis = std::make_shared<int>(-1);
    auto all = std::make_shared<bool>(false);
    auto fields = std::make_shared<std::vector<std::string>>();
    command->add_option("tensor", *a, "The tensor to check, a: a file of .npy or .pb")
        ->type_name("<a.npy|a.pb>")
        ->required();
    command
        ->add_option("reference", *b, "The reference to check it against, b: a file of .npy or .pb")
        ->type_name("<b.npy|b.pb>")
        ->required();
    command->add_option("--atol", *atol, "The difference that is close whatever the values")
        ->type_name("<x>")
        ->capture_default_str()
        ->check(CLI::NonNegativeNumber.description(""));
    command->add_option("--rtol", *rtol, "The difference that is close, of |b|")
        ->type_name("<x>")
        ->capture_default_str()
        ->check(CLI::NonNegativeNumber.description(""));
    CLI::Option* axis_option =
        command
            ->add_option(
                "--axis",
                *axis,
                "The axis of the columns, -1 the last (default: the last, and one column for a "
                "vector)"
            )
            ->type_name("<n>");
    command->add_flag("-a,--all", *all, "Print every column, not only those that differ");
    std::string names;
    for (const std::string& field : tensor_diff::kFields) {
        names += (names.empty() ? "" : ", ") + field;
    }
    command
        ->add_option(
            "-o,--field",
            *fields,
            "Print only the values of these fields, a line per column: " + names
        )
        ->type_name("<field>")
        // One value a --field, so that the next argument is not a field; a,b as
        // a and b.
        ->allow_extra_args(false)
        ->delimiter(',')
        ->check(CLI::IsMember(tensor_diff::kFields).description(""));
    command->callback([=] {
        tensor::Diff diff;
        try {
            const tensor::Tensor left = tensor::Load(*a);
            const tensor::Tensor right = tensor::Load(*b);
            diff = tensor::Compare(
                left.get(),
                right.get(),
                *atol,
                *rtol,
                axis_option->count() > 0 ? std::optional<int>(*axis) : std::nullopt
            );
        } catch (const std::exception& error) {
            // Trouble is 2, as of cmp: 1 is for tensors that differ.
            log::Error(error.what());
            throw Exit{2};
        }
        std::vector<std::vector<std::string>> rows;
        if (fields->empty()) {
            rows.push_back(tensor_diff::kFields);
        }
        const std::vector<std::string>& columns = fields->empty() ? tensor_diff::kFields : *fields;
        for (const tensor::Column& column : diff.columns) {
            if (!*all && column.differ == 0) {
                continue;
            }
            std::vector<std::string> row;
            row.reserve(columns.size());
            for (const std::string& field : columns) {
                row.push_back(tensor_diff::Value(column, field));
            }
            rows.push_back(std::move(row));
        }
        if (fields->empty()) {
            std::fputs(tensor_diff::Head(diff, *atol, *rtol).c_str(), stdout);
            if (rows.size() > 1) {
                std::fputs("\n", stdout);
                tensor_diff::Table(rows);
            }
        } else {
            for (const std::vector<std::string>& row : rows) {
                std::string line;
                for (const std::string& value : row) {
                    line += (line.empty() ? "" : "\t") + value;
                }
                std::printf("%s\n", line.c_str());
            }
        }
        std::fflush(stdout);
        if (diff.differ > 0) {
            throw Exit{1};
        }
    });
    return command;
}

} // namespace empiric
