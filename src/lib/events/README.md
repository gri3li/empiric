# src/lib/events/

## Purpose

The events of TensorBoard that empiric writes: the graph of a mount, for the
tab Graphs. For [empiricd](../../cmd/empiricd/README.md).

## Rules

- The events are files of TensorBoard, `events.out.tfevents.*`, written by
  `tensorflow::EventsWriter` of TensorFlow, as a summary writer writes them.
- empiric writes only the graph: it is definition, and empiricd owns it. The
  scalars, histograms and the rest are of the runs: the summary ops of the
  graph write them, on the server, to where the graph tells.
- The graph goes to the run `graph`, `<logdir>/graph/` (`kGraphRun`), apart
  from the runs of the summaries, so that TensorBoard shows it as a run of
  its own.
- `GraphWriter` keeps one file for its whole life and writes each graph at the
  next step: TensorBoard shows the last. A new process starts a new file;
  TensorBoard reads them all, and the last graph is still the one it shows.
- A graph the same as the last one but for the times of its nodes
  (`_btime`, `_mtime`, `_ctime`) is not written again: a touch does not grow
  the file. The times are left out of the event too.
- The directory and the file are made at the first write.
- An error throws `std::runtime_error` that names the directory.
