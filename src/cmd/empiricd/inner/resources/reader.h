// The values of the resources, what runs have created and a server holds.
// Nothing is kept: each call asks the server, and calls may run concurrently,
// each with its own graph and session.

#pragma once

#include <optional>
#include <string>

#include "cmd/empiricd/inner/resources/action.h"
#include "inner/tensor/formatter.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::cmd::empiricd::inner::resources {

    class Reader {
      public:
        // What it takes must outlive it.
        explicit Reader(const ::empiric::inner::tensor::Formatter& tensor_formatter)
            : tensor_formatter_(tensor_formatter) {}

        // The value of the resource `name` that `declaration` declares, on the
        // server at `target` ("grpc://localhost:<port>"), as text of tensor/: of a
        // table, a line per entry, "<key>\t<value>", sorted. None if the server has
        // no value: never set, or destroyed. An empty VariableV2 or table is made
        // by the read, so a mutable table that never existed reads as empty. Throws
        // tf::Error, such as for a dtype unlike the value's, and Refused for an
        // iterator, which reading would move, or a node that declares no resource.
        std::optional<std::string> Read(
            const std::string& target,
            const std::string& name,
            const tensorflow::NodeDef& declaration
        ) const;

      private:
        // None if it was never initialized.
        std::optional<std::string> Table(
            Action& action,
            const std::string& target,
            TF_Operation* table
        ) const;

        // Whether it has a value, then the value: two runs of one session.
        std::optional<std::string> Variable(
            Action& action,
            const std::string& target,
            TF_Operation* variable
        ) const;
        const ::empiric::inner::tensor::Formatter& tensor_formatter_;
    };

}
