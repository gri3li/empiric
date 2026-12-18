// The status of a mount or a board, as empiric mount status, mount up, board
// status and board up print it: one format for both, a block each. Its first
// line names the object, the target of the mount or the address of the
// board; then a field a line, in the same order for both: what it is, then
// where it listens, then its paths.
//
//   /mnt/graph
//     state   up
//     pid     19
//     listen  grpc://127.0.0.1:1561
//     graph   /g/graph.pbtxt
//     logdir  /g/graph.events
//     log     /g/graph.logs/empiricd.log
//
// A field with no value is "-". Blocks are apart by an empty line. With
// -o <field>, only the values, a line per object, for a script:
// `empiric board status -o pid /mnt/g`; more fields, by -o a,b or -o a -o b,
// are on one line, apart by a tab.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>
#include <vector>

#include "boards/boards.h"
#include "mounts/mounts.h"

namespace empiric::status {

// The fields, in the order of a block.
extern const std::vector<std::string> kFields;

// A mount or a board: the line that names it, and its fields, those of
// kFields, in that order.
struct Status {
    std::string name;
    std::vector<std::string> values; // a value per field of kFields, "-" for none
};

// The fields of -o, as given: the command checks them.
using Selection = std::shared_ptr<std::vector<std::string>>;

// Adds -o, --field to `command`, and returns what it gets.
Selection AddField(CLI::App* command);

// Prints `all`: blocks, or with `fields` their values only.
void Print(const std::vector<Status>& all, const std::vector<std::string>& fields);

// The status of a mount. Its empiricd may be gone: then it is dead, with no
// process, nor server, and a note on stderr says how to unmount it.
Status Of(const mounts::Mount& mount);

// The status of a board: named by its address, where a browser opens it. A
// board that is gone is not one (boards::List()): it is up.
Status Of(const boards::Board& board);

} // namespace empiric::status
