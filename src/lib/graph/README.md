# src/lib/graph/

## Purpose

A computational graph and its nodes.

## Rules

- The inputs of a node are names of other nodes, and their order matters.
- A node has up to `MAX_ATTRS` attributes and `MAX_INPUTS` inputs.
- The caller frees the text that `NodeDefinition()` returns.
