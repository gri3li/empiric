#include "cmd/empiric/handlers/node/inner/put_checker.h"

#include "inner/definition/checked.h"

namespace empiric::cmd::empiric::handlers::node {

    tensorflow::NodeDef PutChecker::Check(
        const tensorflow::GraphDef& def,
        const tensorflow::NodeDef& node,
        const std::string& function
    ) const {
        tensorflow::GraphDef next = def;
        node_editor_.Put(
            next,
            node,
            function
        ); // the structure first: names, inputs of nodes that exist
        if (!function.empty()) {
            const ::empiric::inner::definition::Checked checked(next);
            function_checker_.Check(next, function);

            return node;
        }
        ::empiric::inner::definition::Checked checked(def);
        if (!checked.Has(node.name())) {
            return checked.Extend(node);
        }
        node_editor_.Put(next, checked.Complete(node));

        return ::empiric::inner::definition::Checked(next).Canonical(node.name());
    }

}
