// A library of custom ops, a .so as tf.load_op_library takes it: its ops join
// the registry of TensorFlow and its kernels the devices of this process, so a
// graph with them is checked and run as one of the ops of TensorFlow. Its code
// runs in this process.

#pragma once

#include <string>

namespace empiric::inner::op {

    class LibraryLoader {
      public:
        // Loads the library at `path` for the life of the process; one loaded
        // already stays as it is. Throws tf::Error("<path>: ...") when it cannot
        // be loaded, such as one built for another TensorFlow.
        void Load(const std::string& path) const;
    };

}
