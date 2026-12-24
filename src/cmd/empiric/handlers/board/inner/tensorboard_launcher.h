// TensorBoard as a process: started in the background, in a session of its
// own, with its output in a log, and waited for until it answers.

#pragma once

#include <string>

#include "cmd/empiric/handlers/board/inner/board.h"
#include "cmd/empiric/inner/process/launcher.h"
#include "inner/endpoint/endpoint.h"

namespace empiric::cmd::empiric::handlers::board {

    class TensorBoardLauncher {
      public:
        // `launcher` must outlive this one.
        explicit TensorBoardLauncher(const inner::process::Launcher& launcher)
            : launcher_(launcher) {}

        // What TensorBoard is started with.
        struct Settings {
            std::string graph{}; // the graph file, whose logs take the log by default
            std::string logdir{}; // what it shows
            std::string log; // the log file, "" for <graph>.logs/tensorboard.log
            std::string level; // of inner::process::Launcher::kLevels: what it writes
            std::string samples; // --samples_per_plugin, "" for none
            bool purge = true; // --purge_orphaned_data
            double reload = 5; // --reload_interval, in seconds
            std::string title; // --window_title
        };

        // Starts the tensorboard of PATH at `at` and returns once it answers.
        // Throws std::runtime_error when there is none, the port is in use, or it
        // exits first, then with what it wrote on stderr, or does not answer.
        Board Launch(
            const ::empiric::inner::endpoint::Endpoint& at,
            const Settings& settings
        ) const;

      private:
        // A number as a person writes it, as --reload_interval and board show tell
        // it: 5, 0.5.
        static std::string Number(double value);

        // How long TensorBoard has to answer: it loads TensorFlow first.
        static constexpr std::chrono::seconds kWait{120};

        // tensorboard in PATH.
        static std::filesystem::path Program();

        const inner::process::Launcher& launcher_;
    };

}
