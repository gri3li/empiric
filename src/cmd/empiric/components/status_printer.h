// The statuses of mounts and boards on stdout. With --color, the names are as
// they are, the values bright blue, the state bold green when up and bold red
// when dead. A field with no value is "-". More objects, as boards by hand on
// one logdir, are apart by an empty line. With --field <field>, only the
// values, a line per object, for a script: `empiric board show --field pid
// /mnt/g`; more fields, by --field a,b or --field a --field b, are on one
// line, apart by a tab.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/components/status.h"
#include "components/text_colorizer.h"

namespace empiric {

class StatusPrinter {
public:
    // `colorizer` must outlive the printer.
    explicit StatusPrinter(const TextColorizer& colorizer)
        : colorizer_(colorizer) {}

    // Prints `all` as show does: blocks, or with `fields` their values only.
    void Print(const std::vector<Status>& all, const std::vector<std::string>& fields) const;

    // Prints `all` as ls does: a line each, its graph, which names it to show,
    // or with `fields` their values.
    void PrintList(const std::vector<Status>& all, const std::vector<std::string>& fields) const;

private:
    // A line of a block, "state   up".
    std::string BlockLine(const std::string& name, const std::string& value) const;

    const TextColorizer& colorizer_;
};

} // namespace empiric
