// empiric op show [--raw] <Op>: one op of TensorFlow, as `node mk`
// needs it: its signature, its summary and description when TensorFlow has
// them, its attributes with their types, allowed values and defaults, the
// devices of its kernels, and an example of `empiric node mk`:
//
//   MatMul(a: T, b: T) -> product: T
//
//   kernels CPU
//
//   attrs
//     T           type, one of bfloat16 half float ...
//     transpose_a bool = false
//
//   example
//     empiric node mk nodes/matmul.pbtxt MatMul --input a --input b
//
// The same form as node show: its fields, a name and a value, then its
// parts, each a heading on a line of its own.
//
// An op TensorFlow does not know is an error with the names near it, as of
// `node mk`. --raw prints its OpDef in the text format instead.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>

#include "cmd/empiric/handlers/op/inner/attr_formatter.h"
#include "cmd/empiric/handlers/op/inner/details_printer.h"
#include "cmd/empiric/handlers/op/inner/example_builder.h"
#include "inner/definition/text_formatter.h"
#include "inner/op/registry.h"
#include "inner/op/signature_formatter.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::op {

inline CLI::App* Show(CLI::App& group, const ::empiric::inner::text::ColorMode& color_mode) {
    CLI::App* command = group.add_subcommand(
        "show",
        "Print one op of TensorFlow: its inputs, outputs, attributes, kernels and an example of "
        "node mk"
    );
    // The values live as long as the command: its callback holds them.
    auto op = std::make_shared<std::string>();
    auto raw = std::make_shared<bool>(false);
    command->add_option("op", *op, "The name of the op, such as MatMul")
        ->type_name("<Op>")
        ->required();
    command->add_flag("--raw", *raw, "Print its OpDef in the text format of protobuf instead");
    command->callback([op, raw, &color_mode] {
        const ::empiric::inner::definition::TextFormatter text_formatter;
        const ::empiric::inner::op::Registry registry;
        const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
        const ::empiric::inner::op::SignatureFormatter formatter(colorizer);
        const AttrFormatter attrs(text_formatter);
        const ExampleBuilder examples;
        const DetailsPrinter
            printer(registry, formatter, colorizer, attrs, examples, text_formatter);

        printer.Print(*op, {.raw = *raw});
    });
    return command;
}

} // namespace empiric::cmd::empiric::handlers::op
