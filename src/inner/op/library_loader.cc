#include "inner/op/library_loader.h"

#include <filesystem>

#include "inner/tf/status.h"
#include "tensorflow/c/c_api.h"

namespace empiric::inner::op {

    tensorflow::OpList LibraryLoader::Load(const std::string& path) const {
        // Absolute: dlopen() looks for a name with no "/" in the directories of
        // the system.
        const std::string file = std::filesystem::absolute(path).string();
        tf::Status status;
        TF_Library* library = TF_LoadLibrary(file.c_str(), status.get());
        status.Check(file);
        // Of the handle: gone with it.
        const TF_Buffer buffer = TF_GetOpList(library);
        tensorflow::OpList ops;
        ops.ParseFromArray(buffer.data, static_cast<int>(buffer.length));
        // The handle only: the library stays loaded.
        TF_DeleteLibraryHandle(library);

        return ops;
    }

}
