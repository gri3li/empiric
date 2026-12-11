# Modules

The code the commands share, a directory per module. `make` puts all of them
into `build/libtf.a`, and a command gets only what it uses.

| Module | What it has |
|---|---|
| [graph](graph/README.md) | a computational graph and its nodes |

## Rules

- A header lies next to its `.c` file and is included with the name of the
  module: `#include "graph/graph.h"`.
- The include guard says where the header is: `TFVFS_<MODULE>_<FILE>_H_`.
- A module does not depend on [a command](../cmd/README.md). It may use other
  modules, without cycles.
- The files are right in the directory of the module: `make` does not look
  deeper.
- A new module comes with a `README.md` and a row in the table above.
