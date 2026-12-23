#include "cmd/empiric/node/inner/node_field_option.h"

#include "cmd/empiric/node/inner/node_area.h"

namespace empiric {

NodeFieldOption::Selection
NodeFieldOption::AddTo(CLI::App* command, const std::string& lines) const {
    auto fields = std::make_shared<std::vector<std::string>>();
    std::string names;
    for (const std::string& field : NodeArea::kFields) {
        names += (names.empty() ? "" : ", ") + field;
    }
    command
        ->add_option(
            "-o,--field",
            *fields,
            "Print only the values of these fields, " + lines + ": " + names
        )
        ->type_name("<field>")
        // One value an -o, so that the next argument is not a field; all of
        // them kept, a,b as a and b.
        ->allow_extra_args(false)
        ->delimiter(',')
        ->check(CLI::IsMember(NodeArea::kFields).description(""));
    return fields;
}

} // namespace empiric
