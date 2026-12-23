// The functions of the graph of the mount of the current directory on stdout,
// as empiric fn ls prints them, one per line, by name, as
// `name<TAB>signature<TAB>calls`:
//
//   SquareOf	(x: float) -> y: float	1
//
// the count of what calls it, nodes and gradients. Made for pipes, as op ls:
// never painted.

#pragma once

#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/node_file.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/op/signature_formatter.h"

namespace empiric::cmd::empiric::handlers::fn {

class ListPrinter {
public:
    // What it takes must outlive it.
    ListPrinter(
        const ::empiric::inner::op::SignatureFormatter& formatter,
        const inner::client::Locator& locator,
        const inner::client::Reader& mount_reader
    )
        : formatter_(formatter)
        , locator_(locator)
        , mount_reader_(mount_reader) {}

    // Prints them. Throws std::runtime_error out of a mount.
    void Print() const;

private:
    const ::empiric::inner::op::SignatureFormatter& formatter_;
    const inner::client::Locator& locator_;
    const inner::client::Reader& mount_reader_;
};

} // namespace empiric::cmd::empiric::handlers::fn
