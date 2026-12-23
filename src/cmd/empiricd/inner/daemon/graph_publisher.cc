#include "cmd/empiricd/inner/daemon/graph_publisher.h"

#include <exception>
#include <string>

namespace empiric::cmd::empiricd::inner::daemon {

void GraphPublisher::Publish(const tensorflow::GraphDef& def) {
    try {
        writer_.Write(def);
    } catch (const std::exception& error) {
        logger_.Warning(std::string("the graph for TensorBoard: ") + error.what());
    }
}

} // namespace empiric::cmd::empiricd::inner::daemon
