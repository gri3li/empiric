// The status of a mount or a board, as empiric mount status, mount up, board
// status and board up print it: one format for both, a field a line, in the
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
// A field with no value is "-". More objects, as boards by hand on one
// logdir, are apart by an empty line. With -o <field>, only the values, a
// line per object, for a script: `empiric board status -o pid /mnt/g`; more
// fields, by -o a,b or -o a -o b, are on one line, apart by a tab.
//
// empiric mount list and board list print the same objects, a line each:
// their graph, which names them to status, or the fields of -o.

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

// A mount or a board: its fields, those of kFields, in that order.
struct Status {
    std::vector<std::string> values; // a value per field of kFields, "-" for none
};

// The fields of -o, as given: the command checks them.
using Selection = std::shared_ptr<std::vector<std::string>>;

// Adds -o, --field to `command`, and returns what it gets.
Selection AddField(CLI::App* command);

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
