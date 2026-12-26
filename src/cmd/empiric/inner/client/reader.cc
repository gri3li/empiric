#include "cmd/empiric/inner/client/reader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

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
        const std::filesystem::path info = root / ::empiric::inner::layout::Location::kInfo;
        const std::filesystem::path file = info / ::empiric::inner::layout::Location::kSnapshot;
        std::string bytes;
        try {
            bytes = ReadFile(info, ::empiric::inner::layout::Location::kSnapshot);
        } catch (const std::runtime_error& error) {
            if (std::filesystem::exists(file)) {
                throw;
            }
            throw std::runtime_error(
                std::string(error.what()) +
                "\nhint: the mount is of an older empiricd: empiric "
                "mount down, then up"
            );
        }
        tensorflow::GraphDef def;
        if (!def.ParseFromString(bytes)) {
            throw std::runtime_error(file.string() + ": not a GraphDef");
        }

        return def;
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
