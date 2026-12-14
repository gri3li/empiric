#include "tf/server.h"

#include <string>

#include "tensorflow/core/protobuf/tensorflow_server.pb.h"
#include "tf/status.h"

namespace empiric::tf {

TF_Server* StartServer(int port) {
    // The job "localhost" of one task, as tf.distribute.Server makes it.
    tensorflow::ServerDef def;
    def.set_job_name("localhost");
    def.set_task_index(0);
    def.set_protocol("grpc");
    tensorflow::JobDef* job = def.mutable_cluster()->add_job();
    job->set_name("localhost");
    (*job->mutable_tasks())[0] = "localhost:" + std::to_string(port);
    const std::string bytes = def.SerializeAsString();

    Status status;
    TF_Server* server = TF_NewServer(bytes.data(), bytes.size(), status.get());
    status.Check("server");
    TF_ServerStart(server, status.get());
    status.Check("server");
    return server;
}

} // namespace empiric::tf
