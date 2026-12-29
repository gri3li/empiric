#include "inner/op/details_formatter.h"

#include <algorithm>
#include <cstddef>
#include <string>

namespace empiric::inner::op {

    std::string DetailsFormatter::Format(const tensorflow::OpDef& def) const {
        std::string details = formatter_.Head(def.name(), def);
        // Its fields, as the block of node show: a label, as it is, in a column
        // as wide as the longest and a space, and a value.
        std::string devices;
        for (const std::string& device : registry_.Devices(def.name())) {
            devices += devices.empty() ? device : ", " + device;
        }
        details += "\n" + colorizer_.Label("kernels", 8) +
            (devices.empty() ? colorizer_.Colorize(
                                   text::Colorizer::Role::kBad,
                                   "none: a server of empiricd does not run it"
                               )
                             : colorizer_.Colorize(text::Colorizer::Role::kValue, devices)) +
            "\n";
        // Then its parts, as those of node show: a heading on a line of its own,
        // - for none. The example is a command to copy, as is.
        details += "\nattrs\n";
        size_t width = 0;
        for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
            width = std::max(width, attr.name().size());
        }
        for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
            details += "  " + colorizer_.Label(attr.name(), width + 1) +
                colorizer_.Colorize(text::Colorizer::Role::kValue, attrs_.Definition(attr)) + "\n";
        }
        if (def.attr_size() == 0) {
            details += colorizer_.Colorize(text::Colorizer::Role::kNone, "-") + "\n";
        }
        details += "\nexample\n  " + examples_.Build(def) + "\n";

        return details;
    }

}
