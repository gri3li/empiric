#include "inner/log/stderr_holder.h"

#include <array>
#include <cstddef>
#include <fcntl.h>
#include <sstream>
#include <string>
#include <sys/mman.h>
#include <sys/types.h>
#include <unistd.h>

namespace empiric::inner::log {

    // Of the process, as its stderr is: -1 when it is not held.
    static int real = -1;
    static int memory = -1;

    // Before the constructors of every library, so with calls of the system only.
    static void Hold(int /*argc*/, char** /*argv*/, char** /*envp*/) {
        real = fcntl(STDERR_FILENO, F_DUPFD_CLOEXEC, 3);
        if (real < 0) {
            return; // closed: there is nowhere to write
        }
        memory = memfd_create("stderr", MFD_CLOEXEC);
        if (memory >= 0) {
            dup2(memory, STDERR_FILENO);
        }
    }

    // The loader runs these before any library starts, of the program alone: a
    // constructor here would run after those of the libraries.
    __attribute__((section(".preinit_array"), used)) static void (*const hold)(
        int,
        char**,
        char**
    ) = Hold;

    void StderrHolder::Release() const {
        if (real < 0) {
            return;
        }
        dup2(real, STDERR_FILENO);
        close(real);
        real = -1;
        if (memory < 0) {
            return;
        }
        std::string held;
        std::array<char, 4096> part{};
        for (ssize_t size = 0;
             (size = pread(memory, part.data(), part.size(), static_cast<off_t>(held.size()))) >
             0;) {
            held.append(part.data(), static_cast<std::size_t>(size));
        }
        close(memory);
        memory = -1;
        const std::string rest = Rest(held);
        for (std::size_t at = 0; at < rest.size();) {
            const ssize_t size = write(STDERR_FILENO, rest.data() + at, rest.size() - at);
            if (size <= 0) {
                return;
            }
            at += static_cast<std::size_t>(size);
        }
    }

    std::string StderrHolder::Rest(const std::string& held) {
        std::istringstream lines(held);
        std::string header;
        std::string rest;
        for (std::string line; std::getline(lines, line);) {
            if (line.starts_with("WARNING: All log messages before absl::InitializeLog()")) {
                header = line + "\n";
            } else if (line.find("] oneDNN custom operations are on.") == std::string::npos) {
                rest += line + "\n";
            }
        }

        return rest.empty() ? rest : header + rest;
    }

}
