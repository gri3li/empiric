#include "cmd/empiricd/inner/graph/stamper.h"

#include <map>

#include "google/protobuf/io/coded_stream.h"
#include "google/protobuf/io/zero_copy_stream_impl_lite.h"
#include "inner/definition/times.h"

namespace empiric::cmd::empiricd::inner::graph {

    template <class Next, class Before>
    void Stamper::StampArea(Next& nodes, const Before& before, int64_t now) {
        std::map<std::string, const tensorflow::NodeDef*> old;
        for (const tensorflow::NodeDef& node : before) {
            old[node.name()] = &node;
        }
        for (tensorflow::NodeDef& node : nodes) {
            const auto it = old.find(node.name());
            if (it == old.end()) {
                if (!Find(node, ::empiric::inner::definition::Times::kModifyTime)) {
                    Set(node, ::empiric::inner::definition::Times::kBirthTime, now);
                    Set(node, ::empiric::inner::definition::Times::kModifyTime, now);
                }
                Set(node, ::empiric::inner::definition::Times::kChangeTime, now);
                continue;
            }
            const tensorflow::NodeDef& was = *it->second;
            if (Content(node) != Content(was)) {
                Copy(node, was, ::empiric::inner::definition::Times::kBirthTime);
                Set(node, ::empiric::inner::definition::Times::kModifyTime, now);
                Set(node, ::empiric::inner::definition::Times::kChangeTime, now);
                continue;
            }
            const tensorflow::AttrValue* modify = Find(
                node,
                ::empiric::inner::definition::Times::kModifyTime
            );
            const tensorflow::AttrValue* was_modify = Find(
                was,
                ::empiric::inner::definition::Times::kModifyTime
            );
            const bool touched = modify && (!was_modify || modify->i() != was_modify->i());
            Copy(node, was, ::empiric::inner::definition::Times::kBirthTime);
            if (!touched) {
                Copy(node, was, ::empiric::inner::definition::Times::kModifyTime);
                Copy(node, was, ::empiric::inner::definition::Times::kChangeTime);
                continue;
            }
            Set(node, ::empiric::inner::definition::Times::kChangeTime, now);
        }
    }

    void Stamper::Stamp(
        tensorflow::GraphDef& next,
        const tensorflow::GraphDef& before,
        int64_t now
    ) const {
        StampArea(*next.mutable_node(), before.node(), now);
        // Not mutable_library() of a graph with none: it would make one.
        if (!next.has_library()) {
            return;
        }
        std::map<std::string, const tensorflow::FunctionDef*> old;
        for (const tensorflow::FunctionDef& function : before.library().function()) {
            old[function.signature().name()] = &function;
        }
        const google::protobuf::RepeatedPtrField<tensorflow::NodeDef> none;
        for (tensorflow::FunctionDef& function : *next.mutable_library()->mutable_function()) {
            const auto it = old.find(function.signature().name());
            StampArea(
                *function.mutable_node_def(),
                it == old.end() ? none : it->second->node_def(),
                now
            );
        }
    }

    std::string Stamper::Content(const tensorflow::NodeDef& node) {
        tensorflow::NodeDef copy = node;
        copy.mutable_attr()->erase(::empiric::inner::definition::Times::kBirthTime);
        copy.mutable_attr()->erase(::empiric::inner::definition::Times::kModifyTime);
        copy.mutable_attr()->erase(::empiric::inner::definition::Times::kChangeTime);
        std::string bytes;
        {
            google::protobuf::io::StringOutputStream stream(&bytes);
            google::protobuf::io::CodedOutputStream coded(&stream);
            coded.SetSerializationDeterministic(true);
            copy.SerializeToCodedStream(&coded);
        }

        return bytes;
    }

    const tensorflow::AttrValue* Stamper::Find(const tensorflow::NodeDef& node, const char* name) {
        const auto it = node.attr().find(name);

        return it == node.attr().end() ? nullptr : &it->second;
    }

    void Stamper::Set(tensorflow::NodeDef& node, const char* name, int64_t time) {
        (*node.mutable_attr())[name].set_i(time);
    }

    void Stamper::Copy(tensorflow::NodeDef& to, const tensorflow::NodeDef& from, const char* name) {
        const tensorflow::AttrValue* value = Find(from, name);
        if (value) {
            (*to.mutable_attr())[name] = *value;
        } else {
            to.mutable_attr()->erase(name);
        }
    }

}
