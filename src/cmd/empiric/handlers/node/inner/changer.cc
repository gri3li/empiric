#include "cmd/empiric/handlers/node/inner/changer.h"

#include <CLI/CLI.hpp>
#include <charconv>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <set>
#include <stdexcept>

#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"

namespace empiric::cmd::empiric::handlers::node {

    void Changer::Change(const std::string& file, const Settings& settings) const {
        namespace fs = std::filesystem;
        const fs::path path = fs::absolute(file).lexically_normal();
        const tensorflow::GraphDef graph = mount_reader_.ReadGraph(locator_.Locate(file).root);
        const inner::client::NodeFile located = reader_.Locate(file, graph);
        if (!fs::exists(path)) {
            throw std::runtime_error(file + ": no node; empiric node mk makes it");
        }
        tensorflow::NodeDef def = text_parser_.Node(
            mount_reader_.ReadFile(path.parent_path(), path.filename().string())
        );
        def.set_name(located.location.name); // the path is the name
        const tensorflow::OpDef op_def = op_defs_.Read(def.op(), graph);
        ChangeFields(def, op_def, settings);
        editor_.ResolveBodyInputs(def, located, graph);
        if (!located.location.function.empty()) {
            bodies_.Infer(def, op_def, graph, located.location.function);
        }
        if (settings.device) {
            def.set_device(*settings.device);
        }
        if (!settings.comment.empty()) {
            editor_.SetComment(def, settings.comment);
        } else if (settings.uncomment) {
            if (def.mutable_attr()->erase(::empiric::inner::definition::TextFormatter::kComment) ==
                0) {
                throw CLI::ValidationError("--rm-comment", def.name() + " has no comment");
            }
        }
        const std::string text = writer_.Text(located, graph, def, settings.dry_run);
        if (settings.dry_run) {
            std::fputs(text.c_str(), stdout);
        } else {
            writer_.Write(path, text, false);
        }
    }

    void Changer::ChangeFields(
        tensorflow::NodeDef& node,
        const tensorflow::OpDef& def,
        const Settings& settings
    ) const {
        for (const std::string& pair : settings.replaced) {
            const size_t eq = pair.find('=');
            if (eq == std::string::npos) {
                throw CLI::ValidationError("--input", pair + ": not n=input, such as 1=z");
            }
            const int index = InputIndex("--input", pair.substr(0, eq), node);
            node.set_input(index, pair.substr(eq + 1));
        }
        std::set<int, std::greater<>> gone;
        for (const std::string& text : settings.removed) {
            gone.insert(InputIndex("--rm-input", text, node));
        }
        for (const int index : gone) {
            node.mutable_input()->erase(node.mutable_input()->begin() + index);
        }
        for (const std::string& input : settings.added) {
            node.add_input(input);
        }
        if (!settings.replaced.empty() || !settings.removed.empty() || !settings.added.empty()) {
            std::set<std::string> given;
            for (const std::string& pair : settings.attrs) {
                given.insert(pair.substr(0, pair.find('=')));
            }
            for (const std::string& name : inner::attr::OpDefReader::Inferred(def)) {
                if (!given.contains(name)) {
                    node.mutable_attr()->erase(name);
                }
            }
        }
        for (const std::string& name : settings.dropped) {
            if (!node.attr().contains(name)) {
                std::string message = name + ": " + node.name();
                message += " has no attribute " + name;
                throw CLI::ValidationError("--rm-attr", message);
            }
            node.mutable_attr()->erase(name);
        }
        try {
            attrs_.Set(node, def, settings.attrs);
        } catch (const std::invalid_argument& error) {
            throw CLI::ValidationError("--attr", error.what());
        }
    }

    int Changer::InputIndex(
        const std::string& option,
        const std::string& text,
        const tensorflow::NodeDef& node
    ) const {
        int index = -1;
        const char* end = text.data() + text.size();
        const auto [rest, error] = std::from_chars(text.data(), end, index);
        if (error != std::errc() || rest != end || index < 0) {
            throw CLI::ValidationError(option, text + ": not an index of an input, 0 is the first");
        }
        if (index >= node.input_size()) {
            throw CLI::ValidationError(
                option,
                text + ": " + node.name() + " has " + std::to_string(node.input_size()) +
                    " inputs, 0 to " + std::to_string(node.input_size() - 1)
            );
        }

        return index;
    }

}
