// The status of a mount or a board, as empiric mount show, mount up, board
// show and board up print it: one format for both, a field a line, in the
// same order for both: what it is, then where it listens, then its paths.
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

#pragma once

#include <string>
#include <vector>

namespace empiric::cmd::empiric::inner::process {

struct Status {
    // What a status is of.
    enum class Kind { kMount, kBoard };

    // The fields of a mount, or of a board, in the order of a block.
    static const std::vector<std::string>& Fields(Kind kind);

    Kind kind;
    std::vector<std::string> values; // a value per field, "-" for none
};

} // namespace empiric::cmd::empiric::inner::process
