// The graph of a run of --debug, which the plugin of Debugger V2 needs to show
// the tensors of the debug ops. It goes to the root of the logdir of the mount,
// the only place the plugin reads, into one main set of files,
// tfdbg_events.<seconds>.empiric: the plugin takes graphs from the set of the
// first metadata only. The set is made at the first --debug of the logdir,
// before any trace, its metadata last, so that it is seen whole; each run
// appends to its .graphs. Writers lock .tfdbg.lock in the logdir. To start the
// dumps over, remove all the tfdbg_events.* files together: without the main
// set, the traces of the others have no graph.

#pragma once

#include <string>
#include <vector>

#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/protobuf/debug_event.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    class RunGraphWriter {
      public:
        // Writes to `logdir` a DebuggedGraph `context` and a GraphOpCreation for
        // each node of `def`, of the run `run`. Throws std::runtime_error that
        // names logdir.
        void Write(
            const std::string& logdir,
            const std::string& run,
            const std::string& context,
            const tensorflow::GraphDef& def,
            TF_Graph* graph,
            const std::vector<std::string>& instrumented
        ) const;

      private:
        // An flock on a file, made if there is none.
        class Lock;

        // The file of the lock of the writers of the main set, in the logdir.
        static constexpr const char* kLock = ".tfdbg.lock";

        // The end of the prefix of the main set.
        static constexpr const char* kMain = ".empiric";

        // The prefix of the main set of `logdir`, "" when there is none yet.
        static std::string MainSet(const std::string& logdir);

        // Appends `events` to the file of records `path`, made if there is none.
        static void Append(
            const std::string& logdir,
            const std::string& path,
            const std::vector<tensorflow::DebugEvent>& events
        );

        // Throws std::runtime_error that names `logdir` for a status not ok.
        static void Check(const std::string& logdir, const absl::Status& status);
    };

}
