# src/lib/client/

## Purpose

What a client of a mount of tfvfsd needs from the files alone: the root of
the mount, the node of a file, the address of the server. For the commands of
[tfvfs](../../cmd/tfvfs/README.md).

## Rules

- No connection to tfvfsd: only the files of the mount.
- The root of a mount is the nearest directory above a file with
  `graph.pbtxt` and `nodes/` (`Locate()`); what a path means there is of
  [layout/](../layout/README.md).
- The address of the server is the text of the file `server` at the root,
  such as `grpc://localhost:2222` (`Server()`).
- An error throws `std::runtime_error` that names the file.
