// The graph and the logdir that a name of a board stands for. A board is named
// as a mount is, by the target or the source: its logdir is that of the graph,
// <graph>.events next to it (mounts::Logdir), so a graph names it after the
// unmount too.

#pragma once

#include <string>

namespace empiric::cmd::empiric::handlers::board {

class GraphReader {
public:
    // The graph whose logdir `logdir` is: of a mount first, else a file next to
    // it, by its name, as mounts::Logdir() makes the logdir: /g/graph.events of
    // /g/graph.pbtxt. "" if there is none, such as a logdir of TensorBoard by
    // hand.
    std::string OfLogdir(const std::string& logdir) const;

    // The graph that `name` names: a mount, by its target or its source, or a
    // graph file, mounted or not, as mounts::Path() gives it. A directory that
    // is no mount is an error, std::runtime_error: it has no graph.
    std::string Of(const std::string& name) const;

    // The logdir of the graph that `name` names, as Of() finds it.
    std::string Logdir(const std::string& name) const;

    // The error of no board on the logdir of the graph that `name` names, as
    // the user named it, as the error of no mount of empiricd.
    std::string NoBoard(const std::string& name) const;
};

} // namespace empiric::cmd::empiric::handlers::board
