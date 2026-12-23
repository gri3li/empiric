#include "cmd/empiricd/inner/daemon/graph_publisher.h"

#include <exception>
#include <string>

#include "log/log.h"

namespace empiric::cmd::empiricd::inner::daemon {

void GraphPublisher::Publish(const tensorflow::GraphDef& def) {
    try {
        writer_.Write(def);
    } catch (const std::exception& error) {
        log::Warning(std::string("the graph for TensorBoard: ") + error.what());
    }
}

} // namespace empiric::cmd::empiricd::inner::daemon
