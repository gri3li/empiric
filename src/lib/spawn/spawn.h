// A program in the background, as empiric mount up starts empiricd and
// empiric board up TensorBoard: in a session of its own, its output appended
// to a log, which tells what it wrote when it fails to start; and the levels
// of that log, of --log-level of both.

#pragma once

#include <filesystem>
#include <ios>
#include <string>
#include <sys/types.h>
#include <vector>

namespace empiric::spawn {

// The levels of --log-level, from the least to the most told: error,
// warning, info, debug.
inline const std::vector<std::string> kLevels = {"error", "warning", "info", "debug"};

// The level of --log-level by default: what goes wrong, as the terminal tells
// the rest.
inline const char kLevel[] = "warning";

// The log of a program, `name`, for `graph`, the source of its mount: `log`
// if it names one, else <graph>.logs/<name>.log (mounts::Logs). Its
// directory is created; an error of it, std::runtime_error, has --log-file
// in its hint, as for a graph in a directory only for reading.
std::filesystem::path
LogFile(const std::string& log, const std::string& graph, const std::string& name);

// Starts `argv` in a session of its own, so the end of this terminal does
// not stop it, with stdin from /dev/null and stdout and stderr to `log`, its
// end. The signals are as by default, whatever the mask of this process.
// Throws std::runtime_error.
pid_t Spawn(const std::vector<std::string>& argv, int log);

// What the process `pid` wrote to `log` from `offset` on: its lines, by the
// pid that starts them, as the log of empiricd has them (log/log.h), and the
// lines under them. All the text from `offset` if none has the pid, as a
// message that did not come through that log, or a program of another log.
std::string Tail(const std::filesystem::path& log, std::streamoff offset, pid_t pid);

} // namespace empiric::spawn
