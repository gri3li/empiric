// What TensorFlow writes to stderr while it is loaded, before main(): a note that
// oneDNN is on, at each command, on x86_64 with AVX512_VNNI or AVX_VNNI. No level
// of its log stops it, as it comes before absl reads TF_CPP_MIN_LOG_LEVEL. So stderr
// is held in memory from before the libraries start until main() releases it.
//
// If the process dies in between, what was held is lost with it.

#pragma once

#include <string>

namespace empiric::inner::log {

    class StderrHolder {
      public:
        // Gives stderr back and writes to it what was held, without the note. The
        // first thing of main(). A program that calls it holds stderr from its start.
        void Release() const;

        // `held` without the note, and without the line of absl on where its messages
        // go, if there are no others.
        static std::string Rest(const std::string& held);
    };

}
