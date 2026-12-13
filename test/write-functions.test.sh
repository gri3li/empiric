# functions/ is read-only.
. "$(dirname "$0")/lib.sh"
start example/square.pbtxt
expect_error "Read-only file system" touch "$VFS/functions/SquareOf/n.pbtxt"
expect_error "Read-only file system" rm "$VFS/functions/SquareOf.pbtxt"
