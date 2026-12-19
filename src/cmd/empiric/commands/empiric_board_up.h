// empiric board up [--listen <host:port>] [--samples plugin=n]...
// [--purge <bool>] [--reload seconds] [--title title] target|source: starts
// TensorBoard in the background on a logdir, in a session of its own, with its
// output in a log, and returns once it answers. It prints the board as
// empiric board status does, -o too (status.h); its address alone,
// for a pipe: `xdg-open "$(empiric board up -o listen /mnt/g)"`.
//
// The board shows the logdir of the graph, <graph>.events next to it: a
// mount names it by its target or its source, and a graph file, mounted or
// not, by itself. A board on that logdir already is not started again: it
// is printed, and a note on stderr. --samples, --purge, --reload and --title
// go to TensorBoard as samples_per_plugin, purge_orphaned_data,
// reload_interval and window_title, with its defaults, but the title: the
// file of the graph, graph.pbtxt, so a tab tells which graph it shows.
// --listen is as that of empiric mount up (src/lib/endpoint), at
// 127.0.0.1:6006 by default; a port in use is an error with a free one in its
// hint. If TensorBoard exits first, it prints what TensorBoard wrote and exits
// 1.

#pragma once

#include <CLI/CLI.hpp>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include "../status.h"
#include "boards/boards.h"
#include "endpoint/endpoint.h"
#include "spawn/spawn.h"

namespace empiric {

// What only empiric board up uses.
namespace board_up {

namespace fs = std::filesystem;

// The log when --log-file does not name one: next to that of empiricd, in
// the logs of the graph.
inline const char kLog[] = "<graph>.logs/tensorboard.log";

// --verbosity of TensorBoard, of absl.logging, for a level of spawn::kLevels.
inline std::string Verbosity(const std::string& level) {
    return level == "error" ? "-2" : level == "warning" ? "-1" : level == "info" ? "0" : "1";
}

// TF_CPP_MIN_LOG_LEVEL for a level of spawn::kLevels: the C++ of TensorFlow
// that TensorBoard loads, which absl does not tell.
inline std::string MinLogLevel(const std::string& level) {
    return level == "error" ? "2" : level == "warning" ? "1" : "0";
}

// --samples_per_plugin of TensorBoard from the values of --samples, each
// plugin=n with n of 0 or more, 0 for all: "scalars=0,images=5". Throws
// CLI::ValidationError.
inline std::string Samples(const std::vector<std::string>& samples) {
    std::string text;
    for (const std::string& sample : samples) {
        const size_t eq = sample.find('=');
        const std::string n = eq == std::string::npos ? "" : sample.substr(eq + 1);
        if (eq == 0 || n.empty() || n.find_first_not_of("0123456789") != std::string::npos) {
            throw CLI::ValidationError("--samples", sample + ": not plugin=n, such as scalars=0");
        }
        text += (text.empty() ? "" : ",") + sample;
    }
    return text;
}

// A number as a person writes it, as --reload_interval and board status tell
// it: 5, 0.5.
inline std::string Number(double value) {
    std::ostringstream text;
    text << value;
    return text.str();
}

// How long TensorBoard has to answer: it loads TensorFlow first.
constexpr std::chrono::seconds kWait{120};

// tensorboard in PATH.
inline fs::path Program() {
    const char* path = std::getenv("PATH");
    const std::string dirs = path == nullptr ? "" : path;
    size_t start = 0;
    while (start <= dirs.size()) {
        const size_t end = std::min(dirs.find(':', start), dirs.size());
        const fs::path program = fs::path(dirs.substr(start, end - start)) / "tensorboard";
        if (access(program.c_str(), X_OK) == 0) {
            return program;
        }
        start = end + 1;
    }
    throw std::runtime_error("no tensorboard in PATH; pip install tensorboard");
}

} // namespace board_up

inline CLI::App* EmpiricBoardUp(CLI::App& board) {
    CLI::App* command =
        board.add_subcommand("up", "Start TensorBoard in the background on the logdir of a graph");
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    auto listen = std::make_shared<std::string>("127.0.0.1:6006");
    auto log = std::make_shared<std::string>();
    auto level = std::make_shared<std::string>(spawn::kLevel);
    auto samples = std::make_shared<std::vector<std::string>>();
    auto purge = std::make_shared<bool>(true);
    auto reload = std::make_shared<double>(5);
    auto title = std::make_shared<std::string>();
    command
        ->add_option(
            "graph",
            *dir,
            "The target of a mount, or its source: a graph, whose <graph>.events it shows"
        )
        ->type_name("<target|source>")
        ->required();
    // As --listen of empiric mount up, with the port of TensorBoard.
    command
        ->add_option(
            "-l,--listen",
            *listen,
            "Where to listen: <host:port>, <host> or :<port>; 0.0.0.0 for all"
        )
        ->type_name("<host:port>")
        ->capture_default_str();
    command->add_option("-f,--log-file", *log, "Where TensorBoard writes, appended")
        ->type_name("<file>")
        ->default_str(board_up::kLog);
    // As --log-level of empiric mount up.
    command
        ->add_option(
            "-e,--log-level",
            *level,
            "What TensorBoard writes: error, warning, info or debug"
        )
        ->type_name("<level>")
        ->check(CLI::IsMember(spawn::kLevels).description(""))
        ->capture_default_str();
    const status::Selection fields = status::AddField(command, status::Kind::kBoard);
    // The options of TensorBoard, rarely given: no short names. With its
    // defaults but the title.
    command
        ->add_option(
            "--samples",
            *samples,
            "How many points a tag keeps, of a plugin: scalars=0 keeps all; TensorBoard has 1000 "
            "for scalars"
        )
        ->type_name("<plugin=n>")
        // One value a --samples, so that the next argument is not one; a,b
        // as a and b.
        ->allow_extra_args(false)
        ->delimiter(',');
    command
        ->add_option(
            "--purge",
            *purge,
            "Drop the points of a writer that starts again from an earlier step: true or false"
        )
        ->type_name("<bool>")
        ->default_str("true");
    command
        ->add_option(
            "--reload",
            *reload,
            "How often TensorBoard reads the logdir again, in seconds"
        )
        ->type_name("<seconds>")
        ->check(CLI::NonNegativeNumber.description(""))
        ->capture_default_str();
    command->add_option("--title", *title, "The title of the page of TensorBoard")
        ->type_name("<text>")
        ->default_str("the file of the graph");
    command->callback([dir, listen, log, level, samples, purge, reload, title, fields] {
        namespace fs = std::filesystem;
        const std::string samples_per_plugin = board_up::Samples(*samples);
        endpoint::Endpoint at;
        try {
            at = endpoint::Parse(*listen, {.host = "127.0.0.1", .port = boards::kPort});
        } catch (const std::invalid_argument& error) {
            throw CLI::ValidationError("--listen", error.what());
        }
        const std::string graph = boards::GraphOf(*dir);
        const std::string logdir = mounts::Logdir(graph);
        const std::string window_title =
            title->empty() ? fs::path(graph).filename().string() : *title;
        for (const boards::Board& running : boards::List()) {
            if (running.logdir == logdir) {
                std::fprintf(
                    stderr,
                    "tensorboard %d shows %s already\n",
                    static_cast<int>(running.pid),
                    logdir.c_str()
                );
                status::Print({status::Of(running)}, *fields);
                return;
            }
        }
        // The graph exists, unmounted: a typo is not a new logdir.
        std::error_code error;
        if (!mounts::Resolve(*dir) && !fs::is_regular_file(*dir, error)) {
            throw std::runtime_error(mounts::Path(*dir) + ": no such graph, nor mount of empiricd");
        }
        fs::create_directories(logdir);
        const fs::path program = board_up::Program();
        // Here: TensorBoard would only exit, and another process answer.
        if (!endpoint::Free(at)) {
            throw std::runtime_error(endpoint::InUse(at));
        }

        const fs::path file = spawn::LogFile(*log, graph, "tensorboard");
        const int fd = open(file.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
        if (fd < 0) {
            throw std::runtime_error(file.string() + ": " + std::strerror(errno));
        }
        const off_t offset = lseek(fd, 0, SEEK_END);
        std::vector<std::string> argv = {
            program.string(),
            "--logdir",
            logdir,
            "--host",
            at.host,
            "--port",
            std::to_string(at.port),
            "--verbosity",
            board_up::Verbosity(*level),
            "--purge_orphaned_data",
            *purge ? "true" : "false",
            "--reload_interval",
            board_up::Number(*reload),
            // The tab of each board says which graph it shows.
            "--window_title",
            window_title,
        };
        if (!samples_per_plugin.empty()) {
            argv.insert(argv.end(), {"--samples_per_plugin", samples_per_plugin});
        }
        // To TensorBoard, through the environment it inherits.
        setenv("TF_CPP_MIN_LOG_LEVEL", board_up::MinLogLevel(*level).c_str(), 1);
        pid_t pid = 0;
        try {
            pid = spawn::Spawn(argv, fd);
        } catch (...) {
            close(fd);
            throw;
        }
        close(fd);

        // Until it answers, or exits first. Nothing waits for it after: it
        // lives on, in its own session.
        const auto end = std::chrono::steady_clock::now() + board_up::kWait;
        while (!endpoint::Answers(at)) {
            int status = 0;
            if (waitpid(pid, &status, WNOHANG) == pid) {
                std::cerr << spawn::Tail(file, offset, pid);
                throw std::runtime_error(
                    "tensorboard did not start, exit code " +
                    std::to_string(
                        WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status)
                    ) +
                    "; log " + file.string()
                );
            }
            if (std::chrono::steady_clock::now() > end) {
                throw std::runtime_error(
                    "tensorboard " + std::to_string(pid) + " did not answer in " +
                    std::to_string(board_up::kWait.count()) + " s; log " + file.string()
                );
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        const boards::Board started{
            .pid = pid,
            .logdir = logdir,
            .port = at.port,
            .host = at.host,
            .samples = samples_per_plugin,
            .purge = *purge ? "true" : "false",
            .reload = board_up::Number(*reload),
            .title = window_title,
        };
        status::Print({status::Of(started)}, *fields);
    });
    return command;
}

} // namespace empiric
