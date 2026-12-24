// The list of ops that empiric op ls prints: a line an op, by name, as
// `name<TAB>summary`, the summary when TensorFlow has one.

#pragma once

#include "inner/op/registry.h"

namespace empiric::cmd::empiric::handlers::op {

    class ListPrinter {
      public:
        // Which ops to print.
        struct Options {
            bool internal = false; // the internal ones too, those of _, such as _Send
            bool kernel_only = false; // only those that a server of empiricd runs
        };

        // `registry` must outlive the printer.
        explicit ListPrinter(const ::empiric::inner::op::Registry& registry)
            : registry_(registry) {}

        // Prints the ops of `options` to stdout.
        void Print(const Options& options) const;

      private:
        const ::empiric::inner::op::Registry& registry_;
    };

}
