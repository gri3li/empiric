# library/ is read-only.
. "$(dirname "$0")/lib.sh"
start example/square.pbtxt
expect_error "Read-only file system" touch "$VFS/library/SquareOf/nodes/n.pbtxt"
expect_error "Read-only file system" rm "$VFS/library/SquareOf/function.pbtxt"
expect_error "Read-only file system" mkdir "$VFS/library/g"
