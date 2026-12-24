#include "cmd/empiric/handlers/node/inner/comment_option.h"

namespace empiric::cmd::empiric::handlers::node {

    void CommentOption::AddTo(
        CLI::App* command,
        std::vector<std::string>& lines,
        const std::string& what
    ) const {
        command
            ->add_option(
                "-c,--comment",
                lines,
                "A line of the comment " + what + ", the lines of # at the top of its file"
            )
            ->type_name("<line>")
            // One line a --comment, so that the next argument is not a line; "" as a
            // line too, an empty one.
            ->allow_extra_args(false);
    }

}
