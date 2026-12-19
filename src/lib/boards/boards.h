// The boards of this machine, the processes of TensorBoard, as /proc shows
// them: the logdir each shows, where it listens, and the graph of that
// logdir. A board is named as a mount is, by the target or the source: its
// logdir is that of the graph, <graph>.events next to it (mounts::Logdir), so
// a graph names it after the unmount too. Linux only.

#pragma once

#include <string>
#include <sys/types.h>
#include <vector>

namespace empiric::boards {

// The port of TensorBoard when it is not told one.
constexpr int kPort = 6006;

// A process of TensorBoard.
struct Board {
    pid_t pid;
    std::string logdir; // as it was given, made absolute; "" for none
    int port;
    std::string host; // "" when not given: TensorBoard takes localhost
    // The options of TensorBoard that empiric board up passes, as given, with
    // the defaults of TensorBoard when not given.
    std::string samples{}; // --samples_per_plugin, "" for none
    std::string purge = "true"; // --purge_orphaned_data
    std::string reload = "5"; // --reload_interval, in seconds
    std::string title{}; // --window_title, "" for none
};

// The boards of this machine, by pid: the processes of tensorboard, by their
// --logdir, --port, --host and --bind_all, and --samples_per_plugin,
// --purge_orphaned_data, --reload_interval and --window_title. A zombie is
// not one.
std::vector<Board> List();

// Where a board listens, as it was told: its host, localhost when none.
// http://127.0.0.1:6006.
std::string Listen(const Board& board);

// The graph whose logdir `logdir` is: of a mount first, else a file next to
// it, by its name, as mounts::Logdir() makes the logdir: /g/graph.events of
// /g/graph.pbtxt. "" if there is none, such as a logdir of TensorBoard by
// hand.
std::string GraphOfLogdir(const std::string& logdir);

// The graph that `name` names: a mount, by its target or its source, or a
// graph file, mounted or not, as mounts::Path() gives it. A directory that
// is no mount is an error, std::runtime_error: it has no graph.
std::string GraphOf(const std::string& name);

// The logdir of the graph that `name` names, as GraphOf() finds it:
// <graph>.events next to it (mounts::Logdir).
std::string LogdirOf(const std::string& name);

// The error of no board on the logdir of the graph that `name` names, as the
// user named it, as the error of no mount of empiricd.
std::string NoBoard(const std::string& name);

} // namespace empiric::boards
