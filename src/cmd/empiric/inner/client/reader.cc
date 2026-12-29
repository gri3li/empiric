#include "cmd/empiric/inner/client/reader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <system_error>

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
            throw std::runtime_error(std::string(error.what()) + kOlder);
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
        const std::filesystem::path ops = root / ::empiric::inner::layout::Location::kInfo /
            ::empiric::inner::layout::Location::kOpsDir;
        std::error_code error;
        const std::filesystem::directory_iterator libraries(ops, error);
        if (error) {
            throw std::runtime_error(ops.string() + ": cannot read it" + kOlder);
        }
        for (const std::filesystem::directory_entry& library : libraries) {
            // TensorFlow itself is built in.
            if (library.path().filename() == ::empiric::inner::layout::Location::kTensorFlow) {
                continue;
            }
            std::string path = ReadFile(
                library.path(),
                ::empiric::inner::layout::Location::kLibraryPath
            );
            path.pop_back(); // the line break
            library_loader_.Load(path);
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
