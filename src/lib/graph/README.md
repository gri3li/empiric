# graph

A computational graph, in `graph.h`:

- `Node`: a name, an operation, attributes and inputs. The inputs are names of
  other nodes, and their order matters. A node has up to `MAX_ATTRS` attributes
  and `MAX_INPUTS` inputs.
- `kGraph`, `kNodes`: the nodes and their number.
- `NodeDefinition()`: a node as one text. The caller frees it.

For now the graph is an example, `y = x * w`, written in `graph.c`.
