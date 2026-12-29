// The ops of .empiric/ops/, by library: those of TensorFlow itself and of each
// library of custom ops. They are the same as long as empiricd runs. Internal
// ops, of _, such as _Send, are not here.

#pragma once

#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "cmd/empiricd/inner/files/info.h"
#include "inner/op/details_formatter.h"
#include "inner/op/registry.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiricd::inner::files {

    class OpStore {
      public:
        // Takes the ops of `registry` that are of no library of `info` as those of
        // TensorFlow. `details` must outlive the store.
        OpStore(
            const Info& info,
            const ::empiric::inner::op::Registry& registry,
            const ::empiric::inner::op::DetailsFormatter& details
        );

        // The names of the libraries, sorted.
        std::vector<std::string> Libraries() const;

        // Whether there is the library `library`.
        bool Has(const std::string& library) const;

        // The names of the ops of `library`, sorted.
        std::vector<std::string> Ops(const std::string& library) const;

        // The text of an op, as empiric op show prints it; none if the library has
        // no such op.
        std::optional<std::string> Text(const std::string& library, const std::string& op) const;

      private:
        struct Op {
            tensorflow::OpDef def;
            // Made when first asked for, then kept: TensorFlow looks through all
            // its kernels for an op, and ls -l asks for the size of every text.
            std::string text{};
        };

        using Library = std::map<std::string, Op>;

        const ::empiric::inner::op::DetailsFormatter& details_;
        mutable std::mutex mutex_; // of the texts
        mutable std::map<std::string, Library> libraries_;
    };

}
