#include "inner/tf/status.h"

#include <cctype>
#include <cstddef>
#include <sstream>
#include <vector>

namespace empiric::inner::tf {

    std::string Status::Clean(const std::string& message) {
        std::string text = message;
        const size_t recent = text.find("Recent warning and error logs:");
        if (recent != std::string::npos) {
            text.erase(recent);
        }
        text = FirstRoot(text);
        std::istringstream in(text);
        std::vector<std::string> lines;
        std::string line;
        bool trace = false;
        while (std::getline(in, line)) {
            const std::string trimmed = Trimmed(line);
            if (trimmed.starts_with("=== Source Location Trace")) {
                trace = true;
                continue;
            }
            if (trace) {
                // Its lines are of code, file:line, up to a blank line.
                if (trimmed.empty()) {
                    trace = false;
                }
                continue;
            }
            if (lines.empty() && trimmed.starts_with("From /job:") && trimmed.ends_with(':')) {
                continue;
            }
            if (trimmed.starts_with("[[{{node ")) {
                const std::string node = NodeLine(trimmed);
                if (!node.empty() && !lines.empty()) {
                    lines.back() += " " + node;
                }
                continue;
            }
            if (trimmed.starts_with("[type.googleapis.com/")) {
                continue;
            }
            // The whole OpDef, hundreds of characters, after the error of a node:
            // " while building NodeDef 'm' using Op<...>" or "; NodeDef: ...".
            if (trimmed.starts_with("; NodeDef:")) {
                continue;
            }
            std::string kept = trimmed;
            const size_t node_def = kept.find("; NodeDef:");
            if (node_def != std::string::npos) {
                kept.erase(node_def);
            }
            const size_t building = kept.find(" while building NodeDef");
            if (building != std::string::npos) {
                kept.erase(building);
                // "2 errors while building ...": the errors are on the next lines.
                if (kept.find_first_not_of("0123456789") == kept.find(" errors") &&
                    kept.ends_with(" errors")) {
                    continue;
                }
            }
            lines.push_back(kept);
        }
        std::string clean;
        for (const std::string& kept : lines) {
            if (!kept.empty()) {
                clean += (clean.empty() ? "" : "\n") + kept;
            }
        }

        return clean.empty() ? Trimmed(message) : clean;
    }

    void Status::Check(const std::string& what) const {
        if (TF_GetCode(status_) != TF_OK) {
            throw Error(what + ": " + Clean(TF_Message(status_)));
        }
    }

    std::string Status::Trimmed(const std::string& text) {
        const size_t first = text.find_first_not_of(" \t\n");
        if (first == std::string::npos) {
            return "";
        }
        const size_t last = text.find_last_not_of(" \t\n");

        return text.substr(first, last - first + 1);
    }

    std::string Status::FirstRoot(const std::string& message) {
        const size_t found = message.find("root error(s) found.");
        if (found == std::string::npos) {
            return message;
        }
        const size_t zero = message.find("(0) ", found);
        if (zero == std::string::npos) {
            return message;
        }
        const size_t start = zero + 4;
        size_t end = message.find("\n  (1) ", start);
        const size_t successful = message.find("\n0 successful operations.", start);
        const size_t operations = message.find(" successful operations.", start);
        for (const size_t stop : {successful, operations}) {
            if (stop != std::string::npos && stop < end) {
                // The start of the line of the count.
                const size_t line = message.rfind('\n', stop);
                end = line != std::string::npos && line >= start ? line : stop;
            }
        }

        return message.substr(start, end == std::string::npos ? std::string::npos : end - start);
    }

    std::string Status::NodeLine(const std::string& line) {
        const size_t open = line.find("{{node ");
        const size_t close = line.find("}}", open);
        if (open == std::string::npos || close == std::string::npos) {
            return line;
        }
        const std::string name = line.substr(open + 7, close - open - 7);

        return name.starts_with('_') ? "" : "(node " + name + ")";
    }

}
