#include "server.h"

#include <memory>
#include <stdexcept>
#include <string>

#include "tensorflow/core/protobuf/tensorflow_server.pb.h"

namespace tfvfs {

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

    const std::unique_ptr<TF_Status, decltype(&TF_DeleteStatus)> status(TF_NewStatus(), TF_DeleteStatus);
    TF_Server* server = TF_NewServer(bytes.data(), bytes.size(), status.get());
    if (TF_GetCode(status.get()) != TF_OK) {
        throw std::runtime_error(std::string("server: ") + TF_Message(status.get()));
    }
    TF_ServerStart(server, status.get());
    if (TF_GetCode(status.get()) != TF_OK) {
        throw std::runtime_error(std::string("server: ") + TF_Message(status.get()));
    }
    return server;
}

} // namespace tfvfs
