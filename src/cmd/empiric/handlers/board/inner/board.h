// A board: a process of TensorBoard.

#pragma once

#include <string>
#include <sys/types.h>

namespace empiric::cmd::empiric::handlers::board {

    struct Board {
        // The port of TensorBoard when it is not told one.
        static constexpr int kPort = 6006;

        // Where it listens, as it was told: its host, localhost when none.
        // http://127.0.0.1:6006.
        std::string Listen() const;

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

}
