#include "definition/times.h"

#include <chrono>
#include <map>

#include "google/protobuf/io/coded_stream.h"
#include "google/protobuf/io/zero_copy_stream_impl_lite.h"

namespace empiric::definition {
namespace {

using tensorflow::NodeDef;

// The bytes of `node` without its times, the same for the same node: the
// entries of a map in one order.
std::string Content(const NodeDef& node) {
    NodeDef copy = node;
    copy.mutable_attr()->erase(kBirthTime);
    copy.mutable_attr()->erase(kModifyTime);
    copy.mutable_attr()->erase(kChangeTime);
    std::string bytes;
    {
        google::protobuf::io::StringOutputStream stream(&bytes);
        google::protobuf::io::CodedOutputStream coded(&stream);
        coded.SetSerializationDeterministic(true);
        copy.SerializeToCodedStream(&coded);
    }
    return bytes;
}

// The time `name` of `node`, if it has it.
const tensorflow::AttrValue* Find(const NodeDef& node, const char* name) {
    const auto it = node.attr().find(name);
    return it == node.attr().end() ? nullptr : &it->second;
}

void Set(NodeDef& node, const char* name, int64_t time) {
    (*node.mutable_attr())[name].set_i(time);
}

// The time `name` of `from` in `to`, or none if `from` has none.
void Copy(NodeDef& to, const NodeDef& from, const char* name) {
    const tensorflow::AttrValue* value = Find(from, name);
    if (value) {
        (*to.mutable_attr())[name] = *value;
    } else {
        to.mutable_attr()->erase(name);
    }
}

} // namespace

const char kBirthTime[] = "_btime";
const char kModifyTime[] = "_mtime";
const char kChangeTime[] = "_ctime";

bool IsTime(const std::string& name) {
    return name == kBirthTime || name == kModifyTime || name == kChangeTime;
}

Times TimesOf(const NodeDef& node, int64_t fallback) {
    const auto time = [&](const char* name) {
        const tensorflow::AttrValue* value = Find(node, name);
        return value ? value->i() : fallback;
    };
    return {time(kBirthTime), time(kModifyTime), time(kChangeTime)};
}

int64_t Now() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::system_clock::now().time_since_epoch()
    )
        .count();
}

namespace {

// Stamps `nodes`, of an area after a change, by `before`, of that area before.
template <class Next, class Before>
void StampArea(Next& nodes, const Before& before, int64_t now) {
    std::map<std::string, const NodeDef*> old;
    for (const NodeDef& node : before) {
        old[node.name()] = &node;
    }
    for (NodeDef& node : nodes) {
        const auto it = old.find(node.name());
        if (it == old.end()) {
            if (!Find(node, kModifyTime)) {
                Set(node, kBirthTime, now);
                Set(node, kModifyTime, now);
            }
            Set(node, kChangeTime, now);
            continue;
        }
        const NodeDef& was = *it->second;
        if (Content(node) != Content(was)) {
            Copy(node, was, kBirthTime);
            Set(node, kModifyTime, now);
            Set(node, kChangeTime, now);
            continue;
        }
        const tensorflow::AttrValue* modify = Find(node, kModifyTime);
        const tensorflow::AttrValue* was_modify = Find(was, kModifyTime);
        const bool touched = modify && (!was_modify || modify->i() != was_modify->i());
        Copy(node, was, kBirthTime);
        if (!touched) {
            Copy(node, was, kModifyTime);
            Copy(node, was, kChangeTime);
            continue;
        }
        Set(node, kChangeTime, now);
    }
}

} // namespace

void Stamp(tensorflow::GraphDef& next, const tensorflow::GraphDef& before, int64_t now) {
    StampArea(*next.mutable_node(), before.node(), now);
    // Not mutable_library() of a graph with none: it would make one.
    if (!next.has_library()) {
        return;
    }
    std::map<std::string, const tensorflow::FunctionDef*> old;
    for (const tensorflow::FunctionDef& function : before.library().function()) {
        old[function.signature().name()] = &function;
    }
    const google::protobuf::RepeatedPtrField<NodeDef> none;
    for (tensorflow::FunctionDef& function : *next.mutable_library()->mutable_function()) {
        const auto it = old.find(function.signature().name());
        StampArea(
            *function.mutable_node_def(),
            it == old.end() ? none : it->second->node_def(),
            now
        );
    }
}

} // namespace empiric::definition
