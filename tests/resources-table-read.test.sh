# A table reads as a line per entry, "<key><TAB><value>", sorted.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/tables.pbtxt
on_server vocab/init counts/insert embeddings/insert
tab=$(printf '\t')
expect "$(cat "$VFS/resources/vocab")" "\"apple\"${tab}3
\"pear\"${tab}7" "vocab"
expect "$(cat "$VFS/resources/counts")" "1${tab}1.5
2${tab}0.5" "counts"
expect "$(cat "$VFS/resources/embeddings")" "\"a\"${tab}[1 2]" "embeddings"
