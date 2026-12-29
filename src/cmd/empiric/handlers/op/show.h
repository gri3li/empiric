// empiric op show: one op of TensorFlow, as node mk needs it.
//
// docs/commands/op.md#op-show

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "inner/definition/text_formatter.h"
#include "inner/op/attr_formatter.h"
#include "inner/op/details_formatter.h"
#include "inner/op/example_builder.h"
#include "inner/op/library_loader.h"
#include "inner/op/registry.h"
#include "inner/op/signature_formatter.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::op {

    inline CLI::App* Show(CLI::App& group, const ::empiric::inner::text::ColorMode& color_mode) {
        CLI::App* command = group.add_subcommand(
            "show",
            "Print one op of TensorFlow: its inputs, outputs, attributes, kernels and an example "
            "of "
            "node mk"
        );
        const auto op = std::make_shared<std::string>();
        const auto raw = std::make_shared<bool>(false);
        command->add_option("op", *op, "The name of the op, such as MatMul")
            ->type_name("<Op>")
            ->required();
        command->add_flag("--raw", *raw, "Print its OpDef in the text format of protobuf instead");
        const auto libraries = std::make_shared<std::vector<std::string>>();
        command
            ->add_option(
                "--op-library",
                *libraries,
                "A library of custom ops to load too, a .so as of tf.load_op_library"
            )
            ->type_name("<path>")
            ->allow_extra_args(false);
        command->callback([libraries, op, raw, &color_mode] {
            const ::empiric::inner::definition::TextFormatter text_formatter;
            const ::empiric::inner::op::LibraryLoader library_loader;
            for (const std::string& library : *libraries) {
                library_loader.Load(library);
            }
            const ::empiric::inner::op::Registry registry;
            const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
            const ::empiric::inner::op::SignatureFormatter formatter(colorizer);
            const ::empiric::inner::op::AttrFormatter attrs(text_formatter);
            const ::empiric::inner::op::ExampleBuilder examples;
            const ::empiric::inner::op::DetailsFormatter
                details(registry, formatter, colorizer, attrs, examples);
            const tensorflow::OpDef def = registry.Get(*op);

            std::cout << (*raw ? text_formatter.Message(def) : details.Format(def));
        });

        return command;
    }

}
