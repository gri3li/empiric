# src/lib/events/

## Purpose

TensorBoard events. empiric writes one kind, the graph of a mount for the
Graphs tab, for [empiricd](../../cmd/empiricd/README.md), and reads another,
the tags in a logdir, for `empiric board inspect`
([empiric](../../cmd/empiric/README.md)).

## Rules

- Events are TensorBoard files, `events.out.tfevents.*`, written by
  TensorFlow's `tensorflow::EventsWriter`, the same way a summary writer
  writes them.
- empiric writes only the graph: it is part of the definition, which empiricd
  owns. Scalars, histograms and the rest come from runs: the graph's summary
  ops write them on the server, wherever the graph tells them to.
- The graph goes to the `graph` run, `<logdir>/graph/` (`kGraphRun`), separate
  from the summary runs, so that TensorBoard shows it as a run of its own.
- `GraphWriter` keeps one file for its whole lifetime and writes each graph at
  the next step; TensorBoard shows the latest one. A new process starts a new
  file, named by its time, host and pid, so that a process restarted within
  the same second does not overwrite the previous file. Its steps continue
  after those already in the directory (read with `Tags()`), because
  TensorBoard drops points after a step that goes backwards. TensorBoard
  reads all the files and still shows the latest graph.
- A graph identical to the previous one except for node times (`_btime`,
  `_mtime`, `_ctime`) is not written again, so a `touch` does not grow the
  file. The times are also left out of the event.
- The directory and the file are created on the first write.
- Errors throw `std::runtime_error` naming the directory.
- `Tags()` (`read.h`) reads every event file in a logdir and its
  subdirectories, one run per directory (`.` for the logdir itself), with
  `tensorflow::io::SequentialRecordReader`: it reads all the points, not a
  sample like TensorBoard keeps. A run's files are read in name order, and
  names start with the creation time. A truncated record at the end of a file
  (a file still being written) ends that file; any other error throws.
- A tag is identified by its run and its name; the graph has no name. Its kind
  is the plugin named in its metadata, given in its first point and kept;
  otherwise the kind comes from the value: `scalars` for a `simple_value`,
  `histograms`, `images`, `audio`, `tensors`; `graph` for a `graph_def`. A
  scalar is a `simple_value`, or a single-number tensor in a `scalars` tag;
  for it, `Tags()` keeps the last value and the minimum and maximum, ignoring
  NaN.
- `steps` is the number of distinct steps, since TensorBoard keeps one point
  per step. `disorder` is the number of points, in write order, whose step is
  lower than that of the previous point: this happens when a writer restarts,
  and TensorBoard purges such points.
