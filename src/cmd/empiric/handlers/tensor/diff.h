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
#include <cstdio>
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/tensor/inner/diff_printer.h"
#include "inner/log/logger.h"
#include "inner/tensor/comparer.h"
#include "inner/tensor/diff.h"
#include "inner/tensor/reader.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"
#include "inner/text/table_printer.h"

namespace empiric::cmd::empiric::handlers::tensor {

inline CLI::App* Diff(
    CLI::App& group,
    const ::empiric::inner::text::ColorMode& color_mode,
    const ::empiric::inner::log::Logger& logger
) {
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
    for (const std::string& field : DiffPrinter::kFields) {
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
        ->check(CLI::IsMember(DiffPrinter::kFields).description(""));
    command->callback([=, &color_mode, &logger] {
        const ::empiric::inner::tensor::Reader tensor_reader;
        const ::empiric::inner::tensor::Comparer comparer;
        ::empiric::inner::tensor::Diff diff;
        try {
            const ::empiric::inner::tensor::Tensor left = tensor_reader.Load(*a);
            const ::empiric::inner::tensor::Tensor right = tensor_reader.Load(*b);
            diff = comparer.Compare(
                left.get(),
                right.get(),
                *atol,
                *rtol,
                axis_option->count() > 0 ? std::optional<int>(*axis) : std::nullopt
            );
        } catch (const std::exception& error) {
            // Trouble is 2, as of cmp: 1 is for tensors that differ.
            logger.Error(error.what());
            throw CLI::RuntimeError(2);
        }
        const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
        const ::empiric::inner::text::TablePrinter table(colorizer);
        const DiffPrinter printer(colorizer, table);

        printer.Print(diff, {.atol = *atol, .rtol = *rtol, .all = *all, .fields = *fields});
        std::fflush(stdout);
        if (diff.differ > 0) {
            throw CLI::RuntimeError(1);
        }
    });
    return command;
}

} // namespace empiric::cmd::empiric::handlers::tensor
