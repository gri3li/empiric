// The errors of the C API of TensorFlow as exceptions.

#ifndef TFVFS_TF_STATUS_H_
#define TFVFS_TF_STATUS_H_

#include <stdexcept>
#include <string>

#include "tensorflow/c/c_api.h"

namespace tfvfs::tf {

// An error of TensorFlow: "<what>: <message of TensorFlow>".
struct Error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// A TF_Status that a call of the C API fills; Check() throws its error.
class Status {
public:
    Status() : status_(TF_NewStatus()) {}
    ~Status() { TF_DeleteStatus(status_); }
    Status(const Status&) = delete;
    Status& operator=(const Status&) = delete;

    TF_Status* get() { return status_; }

    // Throws Error("<what>: <message>") unless the last call went well.
    void Check(const std::string& what) const;

private:
    TF_Status* status_;
};

} // namespace tfvfs::tf

#endif // TFVFS_TF_STATUS_H_
