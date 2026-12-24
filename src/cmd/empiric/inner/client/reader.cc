#include "cmd/empiric/inner/client/reader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

#include "inner/definition/text_parser.h"
#include "inner/layout/location.h"
#include "inner/mounts/mount.h"

namespace empiric::cmd::empiric::inner::client {

    std::string Reader::ReadFile(const std::filesystem::path& root, const std::string& name) const {
        const std::filesystem::path path = root / name;
        const std::ifstream in(path);
        std::stringstream text;
        text << in.rdbuf();
        if (!in) {
            throw std::runtime_error(path.string() + ": cannot read it");
        }

        return text.str();
    }

    tensorflow::GraphDef Reader::ReadGraph(const std::filesystem::path& root) const {
        LoadLibraries(root);
        try {
            return text_parser_.Graph(ReadFile(root, "graph.pbtxt"));
        } catch (const std::invalid_argument& error) {
            throw std::runtime_error(
                (root / "graph.pbtxt").string() + ": not a GraphDef: " + error.what()
            );
        }
    }

    std::string Reader::Server(const std::filesystem::path& root) const {
        return InfoOf(root, "server");
    }

    std::string Reader::Logdir(const std::filesystem::path& root) const {
        return InfoOf(root, "logdir");
    }

    void Reader::LoadLibraries(const std::filesystem::path& root) const {
        if (!mounts_.Find(::empiric::inner::mounts::Mount::Path(root.string()))) {
            return;
        }
        std::istringstream lines(
            ReadFile(root / ::empiric::inner::layout::Location::kInfo, "op-libraries")
        );
        std::string library;
        while (std::getline(lines, library)) {
            library_loader_.Load(library);
        }
    }

    std::string Reader::InfoOf(const std::filesystem::path& root, const std::string& name) const {
        std::string text = ReadFile(root / ::empiric::inner::layout::Location::kInfo, name);
        while (!text.empty() && (text.back() == '\n' || text.back() == ' ')) {
            text.pop_back();
        }

        return text;
    }

}
