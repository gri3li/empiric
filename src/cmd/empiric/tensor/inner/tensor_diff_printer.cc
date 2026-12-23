#include "cmd/empiric/tensor/inner/tensor_diff_printer.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "tensorflow/core/framework/types.h"

namespace empiric {
namespace {

// A number, short: 0.0031, 5e-06, inf, nan.
std::string Number(double value) {
    if (std::isnan(value)) {
        return "nan";
    }
    char text[32];
    std::snprintf(text, sizeof(text), "%.3g", value);
    return text;
}

// The value of `field` of `column`, "-" for none.
std::string Value(const tensor::Column& column, const std::string& field) {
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
TextColorizer::Role RoleOf(const std::string& field, const std::string& value) {
    if (value == "-") {
        return TextColorizer::Role::kNone;
    }
    if ((field == "differ" || field == "nan") && value != "0") {
        return TextColorizer::Role::kBad;
    }
    return TextColorizer::Role::kValue;
}

// A type as TensorFlow names it: float, int32.
std::string TypeName(TF_DataType type) {
    return tensorflow::DataTypeString(static_cast<tensorflow::DataType>(type));
}

} // namespace

const std::vector<std::string> TensorDiffPrinter::kFields =
    {"column", "max", "at", "mean", "rel", "differ", "nan"};

void TensorDiffPrinter::Print(const tensor::Diff& diff, const Options& options) const {
    const bool table = options.fields.empty();
    const std::vector<std::string>& names = table ? kFields : options.fields;
    std::vector<std::vector<std::string>> rows;
    if (table) {
        rows.push_back(kFields);
    }
    for (const tensor::Column& column : diff.columns) {
        if (!options.all && column.differ == 0) {
            continue;
        }
        std::vector<std::string> row;
        row.reserve(names.size());
        for (const std::string& field : names) {
            row.push_back(Value(column, field));
        }
        rows.push_back(std::move(row));
    }
    if (table) {
        std::fputs(Head(diff, options).c_str(), stdout);
        if (rows.size() > 1) {
            std::fputs("\n", stdout);
            table_.Print(rows, RoleOf);
        }
        return;
    }
    for (const std::vector<std::string>& row : rows) {
        std::string line;
        for (const std::string& value : row) {
            line += (line.empty() ? "" : "\t") + value;
        }
        std::printf("%s\n", line.c_str());
    }
}

std::string TensorDiffPrinter::Head(const tensor::Diff& diff, const Options& options) const {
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
    return colorizer_.Label("shape", 8) + colorizer_.Colorize(TextColorizer::Role::kValue, shape) +
        "\n" + colorizer_.Label("type", 8) +
        colorizer_.Colorize(TextColorizer::Role::kValue, type) + "\n" +
        colorizer_.Label("differ", 8) +
        colorizer_.Colorize(
            diff.differ > 0 ? TextColorizer::Role::kBad : TextColorizer::Role::kGood,
            counts
        ) +
        "; atol " + Number(options.atol) + ", rtol " + Number(options.rtol) + "\n";
}

} // namespace empiric
