# src/lib/events/

## Purpose

The events of TensorBoard that empiric writes, the graph of a mount, for the
tab Graphs, for [empiricd](../../cmd/empiricd/README.md); and reads, the tags
of a logdir, for `empiric board inspect`
([empiric](../../cmd/empiric/README.md)).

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
  next step: TensorBoard shows the last. A new process starts a new file,
  named by its time, host and pid, so that one started again in the same
  second does not write over the last; its steps go on after those of the
  files there (`Tags()`), as TensorBoard drops the points after a step that
  goes back. It reads them all, and the last graph is still the one it
  shows.
- A graph the same as the last one but for the times of its nodes
  (`_btime`, `_mtime`, `_ctime`) is not written again: a touch does not grow
  the file. The times are left out of the event too.
- The directory and the file are made at the first write.
- An error throws `std::runtime_error` that names the directory.
- `Tags()` (`read.h`) reads every file of events in a logdir and below, a
  run a directory, `.` for the logdir itself, by
  `tensorflow::io::SequentialRecordReader`: all the points, not a sample as
  TensorBoard keeps. The files of a run go in the order of their names,
  which start with their time. A record cut short at the end of a file, one
  being written, ends that file; any other error throws.
- A tag is of its run and its name, the graph of no name. Its kind is the
  plugin of its metadata, told in its first point and kept, else what its
  value is: `scalars` of a `simple_value`, `histograms`, `images`,
  `audio`, `tensors`; `graph` of a `graph_def`. A scalar is a
  `simple_value`, or a tensor of one number of a tag of `scalars`: it has
  the last value, and the least and the greatest, NaN left out.
- `steps` are the steps apart, as TensorBoard keeps a point a step;
  `disorder` the points whose step is below that of the point before, as
  written: a writer that starts again, which TensorBoard purges.
