#include "graph/graph.h"

#include <stdio.h>

// y = x * w
const Node kGraph[] = {
    {"x", "Placeholder", 1, {{"dtype", "float"}}, 0, {0}},
    {"w", "Const", 2, {{"dtype", "float"}, {"value", "2"}}, 0, {0}},
    {"y", "Mul", 1, {{"T", "float"}}, 2, {"x", "w"}},
};
const int kNodes = sizeof(kGraph) / sizeof(kGraph[0]);

char* NodeDefinition(const Node* node) {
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
