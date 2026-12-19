// The events of TensorBoard in a logdir, read from their files: a tag of each
// run with all its points, not a sample as TensorBoard keeps, for empiric
// board inspect. No board, nor HTTP.

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace empiric::events {

// A tag of a run, with what its points say.
struct Tag {
    std::string run; // the directory of its files under the logdir, "." for the logdir
    std::string tag; // "" for the graph
    // scalars, histograms, images, audio, graph, or the plugin of a tensor;
    // tensors for a tensor of no plugin.
    std::string kind;
    int64_t points = 0;
    int64_t steps = 0; // of them, the steps apart: TensorBoard shows a point a step
    int64_t from = 0; // the least step
    int64_t to = 0; // the greatest step
    int64_t disorder = 0; // points of a step below that of the point before, as written
    // The values, of a scalar only: of the point written last, then the least
    // and the greatest, NaN left out; NaN when all are.
    bool scalar = false;
    bool single = false; // of float32, as a summary writer keeps a scalar
    double last = 0;
    double min = 0;
    double max = 0;
};

// The tags of the files of events in `logdir` and below, a run a directory,
// by run, then by tag, the graph first. The files of a run are read in the
// order of their names, which start with the time they were made; a record
// cut short at the end of a file, one being written, ends it. Throws
// std::runtime_error that names a file that cannot be read.
std::vector<Tag> Tags(const std::filesystem::path& logdir);

} // namespace empiric::events
