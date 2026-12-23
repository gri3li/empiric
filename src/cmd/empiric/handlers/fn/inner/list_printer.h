// The functions of the graph of the mount of the current directory on stdout,
// as empiric fn ls prints them, one per line, by name, as
// `name<TAB>signature<TAB>calls`:
//
//   SquareOf	(x: float) -> y: float	1
//
// the count of what calls it, nodes and gradients. Made for pipes, as op ls:
// never painted.

#pragma once

#include "inner/op/signature_formatter.h"

namespace empiric::cmd::empiric::handlers::fn {

class ListPrinter {
public:
    // `formatter` must outlive the printer.
    explicit ListPrinter(const ::empiric::inner::op::SignatureFormatter& formatter)
        : formatter_(formatter) {}

    // Prints them. Throws std::runtime_error out of a mount.
    void Print() const;

private:
    const ::empiric::inner::op::SignatureFormatter& formatter_;
};

} // namespace empiric::cmd::empiric::handlers::fn
