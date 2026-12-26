#include "cmd/empiric/handlers/node/inner/put_checker.h"

#include <memory>
#include <vector>

#include "cmd/empiric/inner/graph/problem.h"
#include "inner/definition/area.h"
#include "inner/definition/checked.h"
#include "inner/tf/status.h"
#include "tensorflow/core/framework/function.h"
#include "tensorflow/core/framework/node_def_util.h"
#include "tensorflow/core/framework/op.h"

namespace empiric::cmd::empiric::handlers::node {

    PutChecker::Checked PutChecker::Check(
        const tensorflow::GraphDef& def,
        const tensorflow::NodeDef& node,
        const std::string& function
    ) const {
        validator_.CheckName(node.name());
        tensorflow::GraphDef next = def;
        validator_.CheckTemporary(::empiric::inner::definition::Area::Of(next, function), node);
        Put(next, node, function);
        Checked checked{.node = node, .broken = ""};
        std::string said; // by TensorFlow: with the names of the inputs and a hint
        if (function.empty()) {
            said = Add(def, checked.node);
            if (!said.empty()) {
                checked.node = node;
            }
            checked.node = Complete(next, checked.node);
            Put(next, checked.node, function);
        }
        std::string own;
        for (const inner::graph::Problem& problem :
             edits_.Check(def, next, function, node.name())) {
            const bool of_node = problem.function == function && problem.node == node.name();
            const std::string text = of_node ? node.name() + ": " + problem.message
                                             : problem.Text();
            if (of_node && problem.own) {
                own += (own.empty() ? "" : "\n") + text;
            } else if (said.empty() || (!of_node && !problem.node.empty())) {
                checked.broken += (checked.broken.empty() ? "" : "\n") + text;
            }
        }
        if (!own.empty()) {
            throw ::empiric::inner::tf::Error(said.empty() ? own : said);
        }
        if (!said.empty()) {
            checked.broken = said + (checked.broken.empty() ? "" : "\n") + checked.broken;
        }

        return checked;
    }

    std::string PutChecker::Add(const tensorflow::GraphDef& def, tensorflow::NodeDef& node) const {
        const ::empiric::inner::definition::Area area{.nodes = nullptr}; // of the graph
        tensorflow::GraphDef called; // the node alone: for the functions it calls
        *called.add_node() = node;
        tensorflow::GraphDef part = parts_.Extract(def, area.Referred(node), called);
        completer_.Complete(part);
        std::unique_ptr<::empiric::inner::definition::Checked> checked;
        try {
            checked = std::make_unique<::empiric::inner::definition::Checked>(part);
        } catch (const ::empiric::inner::tf::Error&) {
            return "";
        }
        try {
            // In a loop the node may be among those it needs.
            node = checked->Has(node.name()) ? checked->Complete(node) : checked->Extend(node);
        } catch (const ::empiric::inner::tf::Error& error) {
            return error.what();
        }

        return "";
    }

    tensorflow::NodeDef PutChecker::Complete(
        const tensorflow::GraphDef& def,
        const tensorflow::NodeDef& node
    ) const {
        tensorflow::GraphDef completed = def;
        Put(completed, node, "");
        completer_.Complete(completed);
        const ::empiric::inner::definition::Area area = ::empiric::inner::definition::Area::Of(
            completed,
            ""
        );
        tensorflow::NodeDef result = area.nodes->Get(area.Find(node.name()));
        const tensorflow::FunctionLibraryDefinition ops(
            tensorflow::OpRegistry::Global(),
            def.library()
        );
        const tensorflow::OpDef* op = nullptr;
        if (ops.LookUpOpDef(result.op(), &op).ok()) {
            tensorflow::AddDefaultsToNodeDef(*op, &result);
        }

        return result;
    }

    void PutChecker::Put(
        tensorflow::GraphDef& def,
        const tensorflow::NodeDef& node,
        const std::string& function
    ) {
        const ::empiric::inner::definition::Area area = ::empiric::inner::definition::Area::Of(
            def,
            function
        );
        const int i = area.Find(node.name());
        *(i < 0 ? area.nodes->Add() : area.nodes->Mutable(i)) = node;
    }

}
