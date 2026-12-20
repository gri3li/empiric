# resources/ has the tables that live on the server: with a shared_name, or
# with use_node_name_sharing; not one of its session only.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/tables.pbtxt
expect "$(names "$VFS/resources")" "counts embeddings vocab" "resources/"
