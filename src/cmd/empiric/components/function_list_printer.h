// The functions of the graph of the mount of the current directory on stdout,
// as empiric fn ls prints them, one per line, by name, as
// `name<TAB>signature<TAB>calls`:
//
//   SquareOf	(x: float) -> y: float	1
//
// the count of what calls it, nodes and gradients. Made for pipes, as op ls:
// never painted.

#pragma once

#include "cmd/empiric/components/op_signature_formatter.h"

namespace empiric {

class FunctionListPrinter {
public:
    // `formatter` must outlive the printer.
    explicit FunctionListPrinter(const OpSignatureFormatter& formatter)
        : formatter_(formatter) {}

    // Prints them. Throws std::runtime_error out of a mount.
    void Print() const;

private:
    const OpSignatureFormatter& formatter_;
};

} // namespace empiric
