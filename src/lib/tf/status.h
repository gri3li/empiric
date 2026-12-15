// The errors of the C API of TensorFlow as exceptions.

#pragma once

#include <stdexcept>
#include <string>

#include "tensorflow/c/c_api.h"

namespace empiric::tf {

// An error of TensorFlow: "<what>: <message of TensorFlow>".
struct Error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// The message of TensorFlow without what is not of this error: the block
// "Recent warning and error logs", which a server adds from its own log, of
// other calls too; each "=== Source Location Trace ===" with its lines of
// code; the task "From /job:...:"; the other errors of "N root error(s)
// found", their first one kept; " while building NodeDef ... using Op<...>"
// and "; NodeDef: ...", the whole OpDef after the error of a node. "[[{{node y}}]]" becomes "(node y)", and goes
// when the node is one of TensorFlow's, such as _send_v_0.
std::string Clean(const std::string& message);

// A TF_Status that a call of the C API fills; Check() throws its error.
class Status {
public:
    Status()
        : status_(TF_NewStatus()) {}

    ~Status() { TF_DeleteStatus(status_); }

    Status(const Status&) = delete;
    Status& operator=(const Status&) = delete;

    TF_Status* get() { return status_; }

    // Throws Error("<what>: <message>") unless the last call went well, the
    // message by Clean().
    void Check(const std::string& what) const;

private:
    TF_Status* status_;
};

} // namespace empiric::tf
