// g++ -std=c++17 graphcoloring.cpp -I../../ -L../../sat/lingelingbcj -lipasirlingelingbcj -o graphcoloring
// g++ -std=c++17 graphcoloring.cpp -I../../ -L../../sat/picosat961 -lipasirpicosat961 -o graphcoloring
// ./graphcoloring inputs/fpsol2.i.1.col


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "ipasir.h"


typedef struct {
    int u, v;
} Edge;

inline int var(int v, int c, int num_colors) {
    return (v - 1) * num_colors + c;
}

int main(int argc, char const *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <graph.col>\n", argv[0]);
        return 1;
    }

    const char *filename = argv[1];
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: cannot open %s\n", filename);
        exit(1);
    }

    int n = 0, m = 0;
    char line[256];
    std::vector<Edge> edges;

    while(fgets(line, sizeof(line), file)){
        if (line[0] == 'c' || strlen(line) < 2) continue;
        if (line[0] == 'p') {
            char tmp[16];
            sscanf(line, "p %s %d %d", tmp, &n, &m);
            printf("Graph with %d vertices/nodes and %d edges.\n", n, m);
        } else if (line[0] == 'e') {
            Edge e;
            sscanf(line, "e %d %d", &e.u, &e.v);
            edges.push_back(e);
        }
    }
    fclose(file);

    printf("Loaded %zu edges.\n", edges.size());

    // Try incrementally with k = 1, 2, 3, ...
    // k = color
    // n = nodes
    for (int k = 1; k <= n; ++k) {
        void *solver = ipasir_init();

        // Jeder Knoten hat mindestens eine Farbe
        for (int v = 1; v <= n; ++v) {
            for (int c = 1; c <= k; ++c)
                ipasir_add(solver, var(v, c, k));
            ipasir_add(solver, 0);  // End of clause
        }

        // Kein Knoten kann zwei Farben gleichzeitig haben
        for (int v = 1; v <= n; ++v) {
            for (int c1 = 1; c1 <= k; ++c1)
                for (int c2 = c1 + 1; c2 <= k; ++c2) {
                    ipasir_add(solver, -var(v, c1, k));
                    ipasir_add(solver, -var(v, c2, k));
                    ipasir_add(solver, 0);
                }
        }

        // Benachbarte Knoten dürfen nicht die gleiche Farbe haben
        for (auto &e : edges) {
            for (int c = 1; c <= k; ++c) {
                ipasir_add(solver, -var(e.u, c, k));
                ipasir_add(solver, -var(e.v, c, k));
                ipasir_add(solver, 0);
            }
        }

        printf("Testing with %d colors...\n", k);
        int result = ipasir_solve(solver);

        if (result == 10) { 
            printf("Graph is %d-colorable!\n", k);

            for (int v = 1; v <= n; ++v) {
                for (int c = 1; c <= k; ++c) {
                    int val = ipasir_val(solver, var(v, c, k));
                    if (val > 0) {
                        printf("Node %d -> Color %d\n", v, c);
                        break;
                    }
                }
            }

            ipasir_release(solver);
            break;
        } else {
            printf("Not %d-colorable.\n", k);
            ipasir_release(solver);
        }
    }

    return 0;
}
