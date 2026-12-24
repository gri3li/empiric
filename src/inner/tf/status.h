// The errors of the C API of TensorFlow as exceptions. Each object of the C
// API has one owner that frees it.

#pragma once

#include <stdexcept>
#include <string>

#include "tensorflow/c/c_api.h"

namespace empiric::inner::tf {

    // An error of TensorFlow: "<what>: <message of TensorFlow>".
    struct Error : std::runtime_error {
        using std::runtime_error::runtime_error;
    };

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

        // The message of TensorFlow without what is not of this error: the block
        // "Recent warning and error logs", which a server adds from its own log, of
        // other calls too; each "=== Source Location Trace ===" with its lines of
        // code; the task "From /job:...:"; the other errors of "N root error(s)
        // found", their first one kept; " while building NodeDef ... using Op<...>"
        // and "; NodeDef: ...", the whole OpDef after the error of a node. "[[{{node y}}]]" becomes
        // "(node y)", and goes when the node is one of TensorFlow's, such as _send_v_0.
        static std::string Clean(const std::string& message);

      private:
        // `text` without its blank lines and spaces at both ends.
        static std::string Trimmed(const std::string& text);

        // The first of "N root error(s) found.\n  (0) CODE: ...\n  (1) ...": its
        // text after "(0) ", up to the next error or the count of what went well.
        static std::string FirstRoot(const std::string& message);

        // "[[{{node y}}]]" as "(node y)", or "" for a node of TensorFlow: _send_v_0.
        static std::string NodeLine(const std::string& line);

        TF_Status* status_;
    };

}
