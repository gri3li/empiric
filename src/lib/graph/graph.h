// A computational graph. The graph is made up in graph.c; no TensorFlow yet.

#ifndef TFVFS_GRAPH_GRAPH_H_
#define TFVFS_GRAPH_GRAPH_H_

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

extern const Node kGraph[];
extern const int kNodes;

// The whole node as one text; free() it.
char* NodeDefinition(const Node* node);

#endif
