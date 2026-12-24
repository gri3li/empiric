// The events of TensorBoard in a logdir, read from their files: a tag of each
// run with all its points, not a sample as TensorBoard keeps, for empiric
// board inspect and for the steps of empiricd. No board, nor HTTP.

#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "inner/events/tag.h"
#include "tensorflow/core/framework/summary.pb.h"

namespace empiric::inner::events {

    class Reader {
      public:
        // The tags of the files of events in `logdir` and below, a run a directory,
        // by run, then by tag, the graph first. The files of a run are read in the
        // order of their names, which start with the time they were made; a record
        // cut short at the end of a file, one being written, ends it. Throws
        // std::runtime_error that names a file that cannot be read.
        std::vector<Tag> Read(const std::filesystem::path& logdir) const;

      private:
        using Key = std::pair<std::string, std::string>; // run, tag

        // A tag as it is read: the step of its point before, for the disorder, and
        // its steps, for those apart.
        struct Reading {
            Tag tag;
            int64_t step = 0;
            std::set<int64_t> steps;
        };

        // The value of a scalar tensor of numbers, and whether it is of float32;
        // none for another.
        static bool ScalarOf(const tensorflow::TensorProto& proto, double& value, bool& single);

        // Adds a point of `step` to the tag `key`, of `kind`, with a value if it
        // is a scalar.
        static void Add(
            std::map<Key, Reading>& tags,
            const Key& key,
            const std::string& kind,
            int64_t step,
            const double* value,
            bool single
        );

        // The kind of a value of a summary: its plugin, or what its field says.
        static std::string KindOf(const tensorflow::Summary::Value& value);

        // Reads the events of one file of the run `run` into `tags`.
        static void ReadFile(
            const std::filesystem::path& path,
            const std::string& run,
            std::map<Key, Reading>& tags
        );
    };

}
