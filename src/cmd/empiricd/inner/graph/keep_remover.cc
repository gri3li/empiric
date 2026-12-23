#include "cmd/empiricd/inner/graph/keep_remover.h"

#include "definition/edit.h"
#include "inner/layout/location.h"

namespace empiric::cmd::empiricd::inner::graph {

bool KeepRemover::Remove(
    tensorflow::GraphDef& def,
    const std::string& name,
    const std::string& function
) const {
    const size_t last = name.rfind('/');
    if (last != std::string::npos &&
        name.substr(last + 1) == ::empiric::inner::layout::Location::kKeep) {
        return false;
    }
    bool removed = false;
    for (size_t slash = name.find('/'); slash != std::string::npos;
         slash = name.find('/', slash + 1)) {
        const std::string keep =
            name.substr(0, slash + 1) + ::empiric::inner::layout::Location::kKeep;
        try {
            definition::Remove(def, keep, function);
            removed = true;
        } catch (const definition::EditError& error) {
            // Not there, or an input of another node: it stays.
            if (error.fault != definition::Fault::kNotFound &&
                error.fault != definition::Fault::kInUse) {
                throw;
            }
        }
    }
    return removed;
}

} // namespace empiric::cmd::empiricd::inner::graph
