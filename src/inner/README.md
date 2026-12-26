# src/inner/

## Purpose

The classes shared by both programs, in packages, a directory a subject:

```
cli11/      CLI11, compiled once, and the layout of --help
definition/ the text and bytes, edits and TensorFlow check of a graph
endpoint/   an address to listen at, of --listen
events/     the events of TensorBoard in a logdir, read
layout/     the paths of the tree of a mount
log/        the messages on stderr
mounts/     the mounts of empiricd on this machine
probe/      the probes of the outputs of a run
source/     the file of a graph: read, saved, and which version is there
op/         the ops of TensorFlow and of libraries of custom ops
tensor/     a tensor as text and in a file, and two compared
tf/         the errors of the C API of TensorFlow
text/       text on a terminal: colors, tables
version/    the versions for --version
```

## Rules

The rules of the code are in [src/](../README.md). A class is here when both
programs use it.
