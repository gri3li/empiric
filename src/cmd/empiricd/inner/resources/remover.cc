#include "cmd/empiricd/inner/resources/remover.h"

#include "cmd/empiricd/inner/resources/action.h"

namespace empiric::cmd::empiricd::inner::resources {

    void Remover::Remove(
        const std::string& target,
        const std::string& name,
        const tensorflow::NodeDef& declaration
    ) const {
        Action action(declaration);
        if (action.kind() == Action::Kind::kLegacyVariable) {
            throw Refused(
                declaration.name() + ": TensorFlow destroys a VariableV2 only with its container"
            );
        }
        TF_Operation* resource = action.Declare(name);
        tensorflow::AttrValue ignore;
        ignore.set_b(true);
        TF_Operation* destroy = action.Add(
            "DestroyResourceOp",
            {{resource, 0}},
            {{"ignore_lookup_error", ignore}}
        );
        action.Run(target, {}, {destroy});
    }

}
