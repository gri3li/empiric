#include "cmd/empiric/handlers/mount/inner/starter.h"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>

#include "inner/mounts/mount.h"

namespace empiric::cmd::empiric::handlers::mount {

    std::optional<::empiric::inner::mounts::Mount> Starter::AlreadyUp(
        const std::string& graph,
        const std::string& dir
    ) const {
        const std::string target = ::empiric::inner::mounts::Mount::Path(dir);
        const std::string source = ::empiric::inner::mounts::Mount::Path(graph);
        if (const std::optional<::empiric::inner::mounts::Mount> there = mounts_.Find(target)) {
            // Up already: as it is, whatever the options, as docker compose
            // up. A note on stderr, the line of a start on stdout.
            const std::optional<pid_t> pid = processes_.Daemon(target);
            if (there->graph == source && pid) {
                logger_.Note("empiricd mounts " + source + " at " + target + " already");

                return there;
            }
            throw std::runtime_error(
                target + ": empiricd mounts " + there->graph + " there already" +
                (pid ? "" : ", and is gone: empiric mount down " + target + " unmounts it")
            );
        }

        return std::nullopt;
    }

    ::empiric::inner::mounts::Mount Starter::Start(
        const std::string& graph,
        const std::string& dir,
        const ::empiric::inner::endpoint::Endpoint& at,
        const EmpiricdLauncher::Settings& settings,
        bool mkdir
    ) const {
        namespace fs = std::filesystem;
        std::string target = ::empiric::inner::mounts::Mount::Path(dir);
        const std::string source = ::empiric::inner::mounts::Mount::Path(graph);
        // Here, as empiricd checks it by a lock, so that its error is not in
        // the log only.
        for (const ::empiric::inner::mounts::Mount& mount : mounts_.List()) {
            if (mount.graph == source) {
                throw std::runtime_error(mount.AlreadyMounted());
            }
        }
        if (!at.Free()) {
            throw std::runtime_error(at.InUse());
        }
        // Here, before empiricd starts: its error would come through the log.
        std::error_code error;
        if (!fs::is_directory(target, error)) {
            if (fs::exists(target, error)) {
                throw std::runtime_error(target + ": not a directory");
            }
            if (!mkdir) {
                throw std::runtime_error(target + ": no such directory; --mkdir creates it");
            }
            fs::create_directories(target);
            // Its parents may be symbolic links: the path as the kernel has it.
            target = ::empiric::inner::mounts::Mount::Path(dir);
        }

        return launcher_.Launch(source, target, at, settings);
    }

}
