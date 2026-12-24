#include "cmd/empiric/handlers/node/inner/run_output_parser.h"

#include <CLI/CLI.hpp>
#include <algorithm>
#include <cstddef>

#include "inner/tensor/writer.h"

namespace empiric::cmd::empiric::handlers::node {

    RunOutputs RunOutputParser::Parse(
        const RunSession& session,
        const std::string& node,
        const std::vector<std::string>& outputs
    ) const {
        RunOutputs result;
        session.Name(node, result.fetches, result.targets);
        // The files of each fetch, none for one printed. An output to a file
        // is not printed, the node's own too; one may go to several files.
        result.files.resize(result.fetches.size());
        for (const std::string& output : outputs) {
            const auto [name, path] = Split(output);
            if (path.empty()) {
                session.Name(name, result.fetches, result.targets);
                result.files.resize(result.fetches.size());
                continue;
            }
            if (!::empiric::inner::tensor::Writer::IsFile(path)) {
                throw CLI::ValidationError("--output " + output + ": a file of .npy or .pb");
            }
            std::vector<TF_Output> one;
            std::vector<TF_Operation*> none;
            session.Name(name, one, none);
            if (one.size() != 1 || !none.empty()) {
                std::string message = "--output ";
                message += output;
                message += ": a file takes one output; ";
                message += name;
                message += " has ";
                message += std::to_string(one.size());
                message += ", such as ";
                message += name;
                message += ":0=@";
                message += path;
                throw CLI::ValidationError(message);
            }
            const auto same = [&one](const TF_Output& fetch) {
                return fetch.oper == one[0].oper && fetch.index == one[0].index;
            };
            const auto found = std::find_if(result.fetches.begin(), result.fetches.end(), same);
            const auto at = static_cast<size_t>(found - result.fetches.begin());
            if (at == result.fetches.size()) {
                result.fetches.push_back(one[0]);
                result.files.emplace_back();
            }
            result.files[at].push_back(path);
        }

        return result;
    }

    std::pair<std::string, std::string> RunOutputParser::Split(const std::string& output) const {
        const size_t at = output.find("=@");
        if (at == std::string::npos) {
            return {output, ""};
        }

        return {output.substr(0, at), output.substr(at + 2)};
    }

}
