#include "cmd/empiric/inner/graph/edit_checker.h"

#include <algorithm>

namespace empiric::cmd::empiric::inner::graph {

    std::vector<Problem> EditChecker::Check(
        const tensorflow::GraphDef& before,
        const tensorflow::GraphDef& after,
        const std::string& function,
        const std::string& node
    ) const {
        const std::vector<Problem> all = checker_.Find(after);
        std::vector<Problem> old = checker_.Find(before);
        std::erase_if(old, [&](const Problem& problem) {
            return problem.function == function && problem.node == node;
        });
        std::vector<Problem> made = New(old, all);
        if (!made.empty()) {
            return made;
        }
        if (all.empty()) {
            const std::vector<Problem> whole = checker_.FindWhole(after);

            return whole.empty() ? whole : New(checker_.FindWhole(before), whole);
        }
        const tensorflow::GraphDef part = function.empty()
            ? parts_.Extract(after, {node})
            : parts_.ExtractFunction(after, function);
        // One that takes something broken: that is told where it is.
        if (!checker_.Find(part).empty()) {
            return {};
        }

        return checker_.FindWhole(part);
    }

    std::vector<Problem> EditChecker::New(
        const std::vector<Problem>& before,
        const std::vector<Problem>& after
    ) {
        std::vector<Problem> made;
        for (const Problem& problem : after) {
            if (std::find(before.begin(), before.end(), problem) == before.end()) {
                made.push_back(problem);
            }
        }

        return made;
    }

}
