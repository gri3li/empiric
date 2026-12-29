// empiric for the unit tests: a whole command line, run in this process, on the
// graph of a UnitMount. The commands read and write files, so each finds the tree
// of the mount as plain files in a directory of its own, the working one, and
// what it has changed there is then done to the mount, in its order: directories
// made, files removed, files written, directories removed.
//
// What needs a real mount is not here: the table of mounts, and the refusal of a
// write by empiricd.

#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "cmd/empiricd/unit_mount.h"

namespace empiric::cmd::empiric {

    class UnitClient {
      public:
        struct Result {
            int code;
            std::string out;
            std::string err;
        };

        // `text` is of the graph, as for UnitMount. node run needs a server:
        // UnitMount::Server().
        explicit UnitClient(const std::string& text, const std::string& server = "");
        ~UnitClient();
        UnitClient(const UnitClient&) = delete;
        UnitClient& operator=(const UnitClient&) = delete;

        // Runs `empiric <args>` in the root of the tree, or in its directory `dir`.
        Result Run(const std::vector<std::string>& args, const std::string& dir = "");

        empiricd::UnitMount& mount() { return mount_; }

        // The root of the tree, for absolute paths.
        const std::filesystem::path& root() const { return root_; }

      private:
        // The files by their paths, "/nodes/y.pbtxt"; a directory has no text and
        // ends in "/".
        using Files = std::map<std::string, std::string>;

        // Adds what is in the directory `path` of the mount.
        void ReadMount(const std::string& path, Files& files);
        Files ReadDisk() const;
        void WriteDisk(const Files& files);
        void Follow(const Files& before, const Files& after);

        empiricd::UnitMount mount_;
        std::filesystem::path root_;
    };

}
