// The objects of the process, made in the order of their dependencies and
// ending in the reverse one. It only makes them and hands them out: a class is
// given what it depends on and knows nothing of the container, which only
// main() and the operations of FUSE see, the latter as private_data.

#pragma once

#include <filesystem>
#include <string>
#include <utility>

#include "cmd/empiricd/inner/daemon/graph_publisher.h"
#include "cmd/empiricd/inner/files/change_runner.h"
#include "cmd/empiricd/inner/files/committer.h"
#include "cmd/empiricd/inner/files/creating_registry.h"
#include "cmd/empiricd/inner/files/draft_store.h"
#include "cmd/empiricd/inner/files/fuse_api.h"
#include "cmd/empiricd/inner/files/info.h"
#include "cmd/empiricd/inner/files/op_store.h"
#include "cmd/empiricd/inner/files/opener.h"
#include "cmd/empiricd/inner/files/tree_builder.h"
#include "cmd/empiricd/inner/files/tree_reader.h"
#include "cmd/empiricd/inner/graph/committer.h"
#include "cmd/empiricd/inner/graph/function_editor.h"
#include "cmd/empiricd/inner/graph/keep_remover.h"
#include "cmd/empiricd/inner/graph/node_editor.h"
#include "cmd/empiricd/inner/graph/scope_editor.h"
#include "cmd/empiricd/inner/graph/store.h"
#include "cmd/empiricd/inner/resources/reader.h"
#include "cmd/empiricd/inner/resources/remover.h"
#include "inner/definition/binary_formatter.h"
#include "inner/definition/completer.h"
#include "inner/definition/function_editor.h"
#include "inner/definition/node_checker.h"
#include "inner/definition/node_editor.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"
#include "inner/definition/validator.h"
#include "inner/events/reader.h"
#include "inner/log/logger.h"
#include "inner/op/attr_formatter.h"
#include "inner/op/details_formatter.h"
#include "inner/op/example_builder.h"
#include "inner/op/registry.h"
#include "inner/op/signature_formatter.h"
#include "inner/source/loader.h"
#include "inner/source/saver.h"
#include "inner/tensor/formatter.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiricd {

    class Container {
      public:
        // Reads the graph in `graph`, as graph::Store does, and throws as it.
        // `logger` must outlive the container.
        Container(
            const std::string& graph,
            inner::files::Info info,
            const ::empiric::inner::log::Logger& logger
        )
            : info_(std::move(info))
            , publisher_(std::filesystem::path(info_.logdir), events_, binary_formatter_, logger)
            , store_(graph, loader_, validator_)
            , graph_committer_(
                  store_,
                  graph,
                  loader_,
                  text_formatter_,
                  validator_,
                  completer_,
                  node_checker_,
                  saver_,
                  logger,
                  [this](const tensorflow::GraphDef& def) { publisher_.Publish(def); }
              )
            , nodes_(graph_committer_, keeps_, node_editor_)
            , scopes_(store_, graph_committer_, nodes_, keeps_, node_editor_)
            , functions_(graph_committer_, function_editor_, op_registry_)
            , runner_(logger)
            , ops_(info_, op_registry_, op_details_)
            , tree_(info_, ops_, text_formatter_, binary_formatter_)
            , reader_(store_, graph_committer_, tree_, drafts_)
            , committer_(nodes_, functions_, runner_, text_parser_)
            , resources_(tensor_formatter_)
            , opener_(reader_, runner_, resources_, info_) {}

        // The container of the request of FUSE that the thread serves.
        static Container& Current() {
            return *static_cast<Container*>(fuse_get_context()->private_data);
        }

        // The files of .empiric/: info().server is the server of the resources,
        // "grpc://localhost:<port>".
        const inner::files::Info& info() const { return info_; }

        inner::daemon::GraphPublisher& publisher() { return publisher_; }

        const inner::graph::Store& store() const { return store_; }

        const inner::graph::NodeEditor& nodes() const { return nodes_; }

        const inner::graph::ScopeEditor& scopes() const { return scopes_; }

        const inner::graph::FunctionEditor& functions() const { return functions_; }

        const inner::files::ChangeRunner& runner() const { return runner_; }

        const inner::files::TreeReader& reader() const { return reader_; }

        inner::files::CreatingRegistry& creating() { return creating_; }

        inner::files::DraftStore& drafts() { return drafts_; }

        const inner::files::Committer& committer() const { return committer_; }

        const inner::resources::Remover& remover() const { return remover_; }

        const inner::files::Opener& opener() const { return opener_; }

      private:
        const inner::files::Info info_;
        ::empiric::inner::definition::TextFormatter text_formatter_;
        ::empiric::inner::definition::BinaryFormatter binary_formatter_;
        ::empiric::inner::definition::Validator validator_;
        ::empiric::inner::definition::NodeEditor node_editor_{validator_};
        ::empiric::inner::definition::FunctionEditor function_editor_{validator_};
        ::empiric::inner::definition::TextParser text_parser_;
        ::empiric::inner::definition::Completer completer_;
        ::empiric::inner::definition::NodeChecker node_checker_;
        ::empiric::inner::op::Registry op_registry_;
        ::empiric::inner::events::Reader events_;
        inner::daemon::GraphPublisher publisher_;
        ::empiric::inner::source::Loader loader_{text_parser_};
        ::empiric::inner::source::Saver saver_{text_formatter_};
        inner::graph::Store store_;
        inner::graph::KeepRemover keeps_{node_editor_};
        inner::graph::Committer graph_committer_;
        inner::graph::NodeEditor nodes_;
        inner::graph::ScopeEditor scopes_;
        inner::graph::FunctionEditor functions_;
        inner::files::ChangeRunner runner_;
        ::empiric::inner::text::Colorizer no_colors_{false}; // files are plain
        ::empiric::inner::op::SignatureFormatter op_signatures_{no_colors_};
        ::empiric::inner::op::AttrFormatter op_attrs_{text_formatter_};
        ::empiric::inner::op::ExampleBuilder op_examples_;
        ::empiric::inner::op::DetailsFormatter
            op_details_{op_registry_, op_signatures_, no_colors_, op_attrs_, op_examples_};
        inner::files::OpStore ops_;
        inner::files::TreeBuilder tree_;
        inner::files::DraftStore drafts_;
        inner::files::TreeReader reader_;
        inner::files::CreatingRegistry creating_;
        inner::files::Committer committer_;
        ::empiric::inner::tensor::Formatter tensor_formatter_;
        inner::resources::Reader resources_;
        inner::resources::Remover remover_;
        inner::files::Opener opener_;
    };

}
