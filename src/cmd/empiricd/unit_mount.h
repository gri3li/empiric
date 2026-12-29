// A mount for the unit tests of empiricd, with no kernel and no daemon: a graph file in a directory of its own, the Container of it, and the
// operations of FUSE of handlers/ called as the kernel calls them. So a test says
// what a user of the files sees, and stays when the classes behind change.
//
// A path is as FUSE gives it, "/nodes/y.pbtxt". An operation gives 0 or the
// errno, not negative. One mount at a time: it takes stderr for its log.

#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

#include "cmd/empiricd/container.h"
#include "inner/log/logger.h"

namespace empiric::cmd::empiricd {

    class UnitMount {
      public:
        // A mount of the graph of `text`, in a file named `name`. Throws as Container.
        // Its server is the one at `server`, such as Server(); none by default.
        explicit UnitMount(
            const std::string& text,
            const std::string& name = "graph.pbtxt",
            const std::string& server = "grpc://127.0.0.1:1561"
        );
        ~UnitMount();
        UnitMount(const UnitMount&) = delete;
        UnitMount& operator=(const UnitMount&) = delete;

        // The text of a graph of tests/data/, such as mul.pbtxt.
        static std::string Data(const std::string& name);

        // The address of a server of TensorFlow in this process, started by the first
        // call, at the loopback. It is one for all the tests, so what a test leaves in
        // it the next one finds: see Clean().
        static const std::string& Server();

        // Removes the values of the resources of the graph, as rm of each does; a
        // VariableV2 keeps its own.
        void Clean(const std::string& path = "/resources");

        // Writes a file as cp does: makes it, or empties it, writes, closes.
        int Put(const std::string& path, const std::string& text);
        // Adds to the end of a file, as >> does.
        int Append(const std::string& path, const std::string& text);
        // The text of a file, as cat gives it; "none" if it cannot be opened.
        std::string Get(const std::string& path);
        // The names in a directory, sorted, hidden ones too, with spaces between.
        std::string Names(const std::string& path);
        bool Has(const std::string& path);
        int Move(const std::string& from, const std::string& to, unsigned int flags = 0);
        int Remove(const std::string& path);
        int MakeDir(const std::string& path);
        int RemoveDir(const std::string& path);
        // Sets the time of a file, in seconds, as touch -d.
        int Touch(const std::string& path, int64_t seconds);
        struct stat Stat(const std::string& path);
        // The time of the last change, in nanoseconds.
        int64_t Time(const std::string& path);

        // The graph file, as other programs see and change it.
        std::string File() const;
        void PutFile(const std::string& text) const;

        const std::string& path() const { return path_; }

        // What the mount has logged so far.
        std::string Log() const;

        // The container that the operations get, as private_data of FUSE.
        static Container* current() { return current_; }

      private:
        // stderr goes to a file while the mount is there.
        class Capture;

        // Closes a file written, and gives what close() does.
        static int Close(const std::string& path, fuse_file_info& info);

        static Container* current_;

        std::filesystem::path dir_;
        std::string path_;
        std::unique_ptr<Capture> capture_;
        ::empiric::inner::log::Logger logger_;
        std::unique_ptr<Container> container_;
    };

}
