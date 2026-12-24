// The versions for --version of empiric and empiricd. Both share one version,
// so both print "empiric".

#pragma once

#include <string>

namespace empiric::inner::version {

    class Formatter {
      public:
        // A line each, TensorFlow first, as loaded now, not as built against: that
        // is what runs.
        //
        //   tensorflow 2.22.0
        //   empiric 0.1.0
        std::string Format() const;
    };

}
