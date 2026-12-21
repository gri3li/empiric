// The status of a mount or a board, as empiric mount show, mount up, board
// show and board up print it: one format for both, a field a line, in the
// same order for both: what it is, then where it listens, then its paths. No
// line names the object: the command was given it.
//
//   state   up
//   pid     19
//   listen  grpc://127.0.0.1:1561
//   graph   /g/graph.pbtxt
//   mount   /mnt/graph
//   logdir  /g/graph.events
//   log     /g/graph.logs/empiricd.log
//
// A board has four fields more, at the end: the options of TensorBoard that
// empiric board up passes, from its command line, with the defaults of
// TensorBoard when not given.
//
//   samples scalars=0
//   purge   true
//   reload  5
//   title   graph.pbtxt
//
// With --color, the names are as they are, the values bright blue, the state
// bold green when up and bold red when dead (src/lib/style). A field with no
// value is "-". More objects, as boards by hand on one logdir, are apart by
// an empty line. With --field <field>, only the values, a line per object, for a
// script: `empiric board show --field pid /mnt/g`; more fields, by --field a,b or
// --field a --field b, are on one line, apart by a tab.
//
// empiric mount ls and board ls print the same objects, a line each:
// their graph, which names them to status, or the fields of -o.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>
#include <vector>

#include "boards/boards.h"
#include "mounts/mounts.h"

namespace empiric::status {

// What a status is of.
enum class Kind { kMount, kBoard };

// The fields of a mount, or of a board, in the order of a block.
const std::vector<std::string>& Fields(Kind kind);

// A mount or a board: its fields, those of Fields(kind), in that order.
struct Status {
    Kind kind;
    std::vector<std::string> values; // a value per field, "-" for none
};

// The fields of --field, as given: the command checks them.
using Selection = std::shared_ptr<std::vector<std::string>>;

// Adds -o, --field of the fields of `kind` to `command`, and returns what it
// gets.
Selection AddField(CLI::App* command, Kind kind);

// Prints `all` as status does: blocks, or with `fields` their values only.
void Print(const std::vector<Status>& all, const std::vector<std::string>& fields);

// Prints `all` as list does: a line each, its graph, or with `fields` their
// values.
void List(const std::vector<Status>& all, const std::vector<std::string>& fields);

// The status of a mount. Its empiricd may be gone: then it is dead, with no
// process, nor server, and a note on stderr says how to unmount it.
Status Of(const mounts::Mount& mount);

// The status of a board, with the mount of its graph if it is mounted. A
// board that is gone is not one (boards::List()): it is up.
Status Of(const boards::Board& board);

} // namespace empiric::status
