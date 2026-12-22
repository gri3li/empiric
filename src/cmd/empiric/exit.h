// An exit with a code and no message, for a command that has told all already:
// empiric tensor diff exits with 1 for tensors that differ and 2 for trouble,
// as cmp(1) and diff(1) do. main() returns the code, and prints nothing.

#pragma once

namespace empiric {

struct Exit {
    int code;
};

} // namespace empiric
