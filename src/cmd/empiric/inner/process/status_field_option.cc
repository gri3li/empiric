#include "cmd/empiric/inner/process/status_field_option.h"

#include <memory>
#include <string>
#include <vector>

namespace empiric::cmd::empiric::inner::process {

    StatusFieldOption::Selection StatusFieldOption::AddTo(
        CLI::App* command,
        Status::Kind kind
    ) const {
        const std::vector<std::string>& all = Status::Fields(kind);
        auto fields = std::make_shared<std::vector<std::string>>();
        std::string names;
        for (const std::string& field : all) {
            names += (names.empty() ? "" : ", ") + field;
        }
        command
            ->add_option(
                "-o,--field",
                *fields,
                "Print only the values of these fields, a line per object: " + names
            )
            ->type_name("<field>")
            // One value an -o, so that the next argument is not a field; all of
            // them kept, a,b as a and b.
            ->allow_extra_args(false)
            ->delimiter(',')
            ->check(CLI::IsMember(all).description(""));

        return fields;
    }

}
