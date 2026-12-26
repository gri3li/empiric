#include "cmd/empiricd/inner/graph/keep_remover.h"

#include <algorithm>

#include "inner/definition/area.h"
#include "inner/definition/node_editor.h"
#include "inner/layout/location.h"

namespace empiric::cmd::empiricd::inner::graph {

    void KeepRemover::Remove(
        tensorflow::GraphDef& def,
        const std::string& name,
        const std::string& function
    ) const {
        const size_t last = name.rfind('/');
        if (last != std::string::npos &&
            name.substr(last + 1) == ::empiric::inner::layout::Location::kKeep) {
            return;
        }
        for (size_t slash = name.find('/'); slash != std::string::npos;
             slash = name.find('/', slash + 1)) {
            const std::string keep = name.substr(0, slash + 1) +
                ::empiric::inner::layout::Location::kKeep;
            const ::empiric::inner::definition::Area area = ::empiric::inner::definition::Area::Of(
                def,
                function
            );
            const bool taken = std::any_of(
                area.nodes->begin(),
                area.nodes->end(),
                [&](const tensorflow::NodeDef& node) { return area.Referred(node).contains(keep); }
            );
            if (area.Find(keep) >= 0 && !taken) {
                node_editor_.Remove(def, keep, function);
            }
        }
    }

}
