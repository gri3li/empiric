// The files of functions, library/<f>/function.pbtxt, written to a mount.

#pragma once

#include <filesystem>
#include <string>

#include "cmd/empiric/inner/client/writer.h"
#include "tensorflow/core/framework/function.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

class Writer {
public:
    // What it takes must outlive it.
    explicit Writer(const inner::client::Writer& mount_writer)
        : mount_writer_(mount_writer) {}

    // The text of the file of a function: all of it but its body, as the mount
    // reads it.
    std::string Text(const tensorflow::FunctionDef& function) const;

    // Writes the file of `function`, checked, to its directory in the mount at
    // `root`.
    void Write(const std::filesystem::path& root, const tensorflow::FunctionDef& function) const;

private:
    const inner::client::Writer& mount_writer_;
};

} // namespace empiric::cmd::empiric::handlers::fn
