#include "cmd/empiric/inner/client/writer.h"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <stdexcept>
#include <unistd.h>

namespace empiric::cmd::empiric::inner::client {

    void Writer::Write(
        const std::filesystem::path& path,
        const std::string& text,
        bool create
    ) const {
        const int flags = O_WRONLY | (create ? O_CREAT | O_EXCL : O_TRUNC);
        const int fd = ::open(path.c_str(), flags, 0644);
        if (fd < 0) {
            throw std::runtime_error(path.string() + ": " + std::strerror(errno));
        }
        const char* data = text.data();
        size_t left = text.size();
        int error = 0;
        while (left > 0) {
            const ssize_t n = ::write(fd, data, left);
            if (n < 0) {
                error = errno;
                break;
            }
            data += n;
            left -= static_cast<size_t>(n);
        }
        if (::close(fd) != 0 && error == 0) {
            error = errno;
        }
        if (error != 0) {
            throw std::runtime_error(path.string() + ": " + std::strerror(error));
        }
    }

}
