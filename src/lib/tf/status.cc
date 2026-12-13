#include "tf/status.h"

namespace tfvfs::tf {

void Status::Check(const std::string& what) const {
    if (TF_GetCode(status_) != TF_OK) {
        throw Error(what + ": " + TF_Message(status_));
    }
}

} // namespace tfvfs::tf
