#include "cmd/empiricd/inner/daemon/tf_server.h"

#include <string>

#include "inner/tf/status.h"
#include "tensorflow/core/protobuf/tensorflow_server.pb.h"

namespace empiric::cmd::empiricd::inner::daemon {

    TF_Server* TfServer::Start(const std::string& address) const {
        // The job "localhost" of one task, as tf.distribute.Server makes it.
        tensorflow::ServerDef def;
        def.set_job_name("localhost");
        def.set_task_index(0);
        def.set_protocol("grpc");
        tensorflow::JobDef* job = def.mutable_cluster()->add_job();
        job->set_name("localhost");
        (*job->mutable_tasks())[0] = address;
        const std::string bytes = def.SerializeAsString();

        ::empiric::inner::tf::Status status;
        TF_Server* server = TF_NewServer(bytes.data(), bytes.size(), status.get());
        status.Check("server");
        TF_ServerStart(server, status.get());
        status.Check("server");

        return server;
    }

}
