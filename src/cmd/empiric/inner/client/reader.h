// The files of a mount: nothing is asked of empiricd. Each method throws
// std::runtime_error that names the file.

#pragma once

#include <filesystem>
#include <string>

#include "inner/definition/text_parser.h"
#include "inner/mounts/registry.h"
#include "inner/op/library_loader.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::inner::client {

    class Reader {
      public:
        // What it takes must outlive it.
        Reader(
            const ::empiric::inner::definition::TextParser& text_parser,
            const ::empiric::inner::mounts::Registry& mounts,
            const ::empiric::inner::op::LibraryLoader& library_loader
        )
            : text_parser_(text_parser)
            , mounts_(mounts)
            , library_loader_(library_loader) {}

        // The text of the file `name` in the directory `root`, such as graph.pbtxt.
        std::string ReadFile(const std::filesystem::path& root, const std::string& name) const;

        // The whole graph of the mount at `root`, read once from its graph.pbtxt:
        // one version of it, however it changes after. A node keeps its comment in
        // the attribute _comment.
        // The libraries of custom ops of the mount are loaded first, from its file
        // .empiric/op-libraries: its nodes may be of their ops.
        tensorflow::GraphDef ReadGraph(const std::filesystem::path& root) const;

        // The address of the server of the mount at `root`, from its file
        // .empiric/server: "grpc://localhost:<port>".
        std::string Server(const std::filesystem::path& root) const;

        // The directory of the events of TensorBoard of the mount at `root`, from
        // its file .empiric/logdir.
        std::string Logdir(const std::filesystem::path& root) const;

      private:
        // The value of the file `name` of .empiric/: its text without the line
        // break.
        std::string InfoOf(const std::filesystem::path& root, const std::string& name) const;
        // Loads the libraries of the mount at `root`. Only of a mount of empiricd
        // by the table of mounts: any directory may have .empiric/, and loading a
        // library runs its code.
        void LoadLibraries(const std::filesystem::path& root) const;

        const ::empiric::inner::definition::TextParser& text_parser_;
        const ::empiric::inner::mounts::Registry& mounts_;
        const ::empiric::inner::op::LibraryLoader& library_loader_;
    };

}
