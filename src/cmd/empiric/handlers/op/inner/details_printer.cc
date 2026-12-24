#include "cmd/empiric/handlers/op/inner/details_printer.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <string>

#include "inner/definition/text_formatter.h"

namespace empiric::cmd::empiric::handlers::op {

    void DetailsPrinter::Print(const std::string& name, const Options& options) const {
        const tensorflow::OpDef def = registry_.Get(name);
        const std::string text = options.raw ? text_formatter_.Message(def) : Text(def);
        std::fputs(text.c_str(), stdout);
    }

    std::string DetailsPrinter::Text(const tensorflow::OpDef& def) const {
        std::string text = formatter_.Head(def.name(), def);
        // Its fields, as the block of node show: a label, as it is, in a column
        // as wide as the longest and a space, and a value.
        std::string devices;
        for (const std::string& device : registry_.Devices(def.name())) {
            devices += devices.empty() ? device : ", " + device;
        }
        text += "\n" + colorizer_.Label("kernels", 8) +
            (devices.empty()
                 ? colorizer_.Colorize(
                       ::empiric::inner::text::Colorizer::Role::kBad,
                       "none: a server of empiricd does not run it"
                   )
                 : colorizer_.Colorize(::empiric::inner::text::Colorizer::Role::kValue, devices)) +
            "\n";
        // Then its parts, as those of node show: a heading on a line of its own,
        // - for none. The example is a command to copy, as is.
        text += "\nattrs\n";
        size_t width = 0;
        for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
            width = std::max(width, attr.name().size());
        }
        for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
            text += "  " + colorizer_.Label(attr.name(), width + 1) +
                colorizer_.Colorize(
                    ::empiric::inner::text::Colorizer::Role::kValue,
                    attrs_.Definition(attr)
                ) +
                "\n";
        }
        if (def.attr_size() == 0) {
            text += colorizer_.Colorize(::empiric::inner::text::Colorizer::Role::kNone, "-") + "\n";
        }
        text += "\nexample\n  " + examples_.Build(def) + "\n";

        return text;
    }

}
