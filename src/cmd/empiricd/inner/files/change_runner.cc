#include "cmd/empiricd/inner/files/change_runner.h"

#include <cerrno>
#include <exception>

#include "cmd/empiricd/inner/graph/change_error.h"
#include "cmd/empiricd/inner/resources/refused.h"

namespace empiric::cmd::empiricd::inner::files {

    int ChangeRunner::Run(
        const std::string& what,
        const std::string& path,
        const std::function<void()>& change
    ) const {
        const std::string done = what + " " + path;
        try {
            change();
            logger_.Info(done);

            return 0;
        } catch (const graph::ChangeError& error) {
            logger_.Error(done + ": " + error.what());

            return -error.code;
        } catch (const resources::Refused& error) {
            logger_.Error(done + ": " + error.what());

            return -EPERM;
        } catch (const std::exception& error) {
            logger_.Error(done + ": " + error.what());

            return -EIO;
        }
    }

}
