// A prototype: a graph as a read-only file system, a directory per node. The
// graph is made up here; no TensorFlow yet.
//
//   nodes/y/def          the whole node as one text
//   nodes/y/op           Mul
//   nodes/y/attrs/T      float
//   nodes/y/inputs/0     -> ../../x
//
//   tfvfs <dir>      mounts it at <dir>; fusermount3 -u <dir> unmounts

#define FUSE_USE_VERSION 31

#include <errno.h>
#include <fuse.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_ATTRS 4
#define MAX_INPUTS 4

typedef struct {
    const char* name;
    const char* op;
    int n_attrs;
    const char* attrs[MAX_ATTRS][2]; // name, value
    int n_inputs;
    const char* inputs[MAX_INPUTS]; // names of nodes; the order matters
} Node;

// y = x * w
static const Node kGraph[] = {
    {"x", "Placeholder", 1, {{"dtype", "float"}}, 0, {0}},
    {"w", "Const", 2, {{"dtype", "float"}, {"value", "2"}}, 0, {0}},
    {"y", "Mul", 1, {{"T", "float"}}, 2, {"x", "w"}},
};
static const int kNodes = sizeof(kGraph) / sizeof(kGraph[0]);

// An entry of the tree: a directory, a file, or a link; `content` is the text
// of a file and the target of a link.
typedef struct {
    char* path;
    mode_t mode;
    char* content;
} Entry;

static Entry* g_entries;
static size_t g_count;
static size_t g_capacity;

static char* Format(const char* format, ...) __attribute__((format(printf, 1, 2)));

// A new string, as printf makes it.
static char* Format(const char* format, ...) {
    va_list args;
    va_start(args, format);
    char* text = NULL;
    if (vasprintf(&text, format, args) < 0) {
        abort();
    }
    va_end(args);
    return text;
}

// Adds an entry; takes `path` and `content` (malloc'd, or null).
static void Add(char* path, mode_t mode, char* content) {
    if (g_count == g_capacity) {
        g_capacity = g_capacity == 0 ? 64 : g_capacity * 2;
        g_entries = realloc(g_entries, g_capacity * sizeof(Entry));
        if (g_entries == NULL) {
            abort();
        }
    }
    g_entries[g_count++] = (Entry){path, mode, content != NULL ? content : strdup("")};
}

// The whole node as one text.
static char* Definition(const Node* node) {
    char* text = NULL;
    size_t size = 0;
    FILE* out = open_memstream(&text, &size);
    fprintf(out, "op: %s\n", node->op);
    for (int i = 0; i < node->n_attrs; ++i) {
        fprintf(out, "%s: %s\n", node->attrs[i][0], node->attrs[i][1]);
    }
    if (node->n_inputs > 0) {
        fprintf(out, "inputs:\n");
        for (int i = 0; i < node->n_inputs; ++i) {
            fprintf(out, "  %s\n", node->inputs[i]);
        }
    }
    fclose(out);
    return text;
}

static void MakeTree(void) {
    Add(strdup("/"), S_IFDIR | 0555, NULL);
    Add(strdup("/nodes"), S_IFDIR | 0555, NULL);
    for (int n = 0; n < kNodes; ++n) {
        const Node* node = &kGraph[n];
        Add(Format("/nodes/%s", node->name), S_IFDIR | 0555, NULL);
        Add(Format("/nodes/%s/attrs", node->name), S_IFDIR | 0555, NULL);
        Add(Format("/nodes/%s/inputs", node->name), S_IFDIR | 0555, NULL);
        Add(Format("/nodes/%s/def", node->name), S_IFREG | 0444, Definition(node));
        Add(Format("/nodes/%s/op", node->name), S_IFREG | 0444, Format("%s\n", node->op));
        for (int i = 0; i < node->n_attrs; ++i) {
            Add(Format("/nodes/%s/attrs/%s", node->name, node->attrs[i][0]),
                S_IFREG | 0444,
                Format("%s\n", node->attrs[i][1]));
        }
        // By the number of the input: a node may be an input twice.
        for (int i = 0; i < node->n_inputs; ++i) {
            Add(Format("/nodes/%s/inputs/%d", node->name, i),
                S_IFLNK | 0777,
                Format("../../%s", node->inputs[i]));
        }
    }
}

// The entry at `path`; null if there is none.
static const Entry* Find(const char* path) {
    for (size_t i = 0; i < g_count; ++i) {
        if (strcmp(g_entries[i].path, path) == 0) {
            return &g_entries[i];
        }
    }
    return NULL;
}

static int GetAttr(const char* path, struct stat* st, struct fuse_file_info* info) {
    (void)info;
    const Entry* entry = Find(path);
    if (entry == NULL) {
        return -ENOENT;
    }
    memset(st, 0, sizeof(*st));
    st->st_mode = entry->mode;
    st->st_nlink = S_ISDIR(entry->mode) ? 2 : 1;
    st->st_size = (off_t)strlen(entry->content);
    return 0;
}

static int ReadDir(
    const char* path,
    void* buffer,
    fuse_fill_dir_t fill,
    off_t offset,
    struct fuse_file_info* info,
    enum fuse_readdir_flags flags
) {
    (void)offset;
    (void)info;
    (void)flags;
    const Entry* dir = Find(path);
    if (dir == NULL || !S_ISDIR(dir->mode)) {
        return -ENOENT;
    }
    fill(buffer, ".", NULL, 0, 0);
    fill(buffer, "..", NULL, 0, 0);
    char* prefix = Format("%s%s", path, strcmp(path, "/") == 0 ? "" : "/");
    const size_t length = strlen(prefix);
    for (size_t i = 0; i < g_count; ++i) {
        const char* name = g_entries[i].path + length;
        if (strncmp(g_entries[i].path, prefix, length) == 0 && *name != '\0' &&
            strchr(name, '/') == NULL) {
            fill(buffer, name, NULL, 0, 0);
        }
    }
    free(prefix);
    return 0;
}

static int ReadLink(const char* path, char* buffer, size_t size) {
    const Entry* entry = Find(path);
    if (entry == NULL || !S_ISLNK(entry->mode) || size == 0) {
        return -ENOENT;
    }
    snprintf(buffer, size, "%s", entry->content);
    return 0;
}

static int Read(
    const char* path,
    char* buffer,
    size_t size,
    off_t offset,
    struct fuse_file_info* info
) {
    (void)info;
    const Entry* entry = Find(path);
    if (entry == NULL) {
        return -ENOENT;
    }
    const size_t length = strlen(entry->content);
    const size_t from = (size_t)offset < length ? (size_t)offset : length;
    const size_t n = size < length - from ? size : length - from;
    memcpy(buffer, entry->content + from, n);
    return (int)n;
}

int main(int argc, char* argv[]) {
    MakeTree();
    struct fuse_operations operations = {
        .getattr = GetAttr,
        .readdir = ReadDir,
        .readlink = ReadLink,
        .read = Read,
    };
    return fuse_main(argc, argv, &operations, NULL);
}
