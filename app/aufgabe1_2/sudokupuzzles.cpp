// g++ -std=c++17 sudokupuzzles.cpp -I../../ -L../../sat/lingelingbcj -lipasirlingelingbcj -o graphcoloring
// g++ -std=c++17 sudokupuzzles.cpp -I../../ -L../../sat/picosat961 -lipasirpicosat961 -o sudokupuzzles
// ./sudokupuzzles inputs/fpsol2.i.1.col


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "ipasir.h"
using namespace std;


inline int var(int row, int colum, int number, int field){
    // r,c,d in 1..N
    return (row-1)*field*field + (colum-1)*field + number;
}

int main(int argc, char const *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <SudokuPuzzle>\n", argv[0]);
        printf("Input format: first line n (order), then N=n^2 lines with N integers (0 empty)\n");
        return 1;
    }

    const char *filename = argv[1];
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: cannot open %s\n", filename);
        exit(1);
    }

    int n;
    if (fscanf(file, "%d", &n) != 1) {
        fprintf(stderr, "Error: cannot read n from file.\n");
        fclose(file);
        return 1;
    }

    int N = n*n;
    vector<vector<int>> grid(N+1, vector<int>(N+1, 0));

    for (int row = 1; row <= N; row++) {
        for (int col = 1; col <= N; col++) {
            if (fscanf(file, "%d", &grid[row][col]) != 1) {
                fprintf(stderr, "Error: not enough numbers in Sudoku file.\n");
                fclose(file);
                return 1;
            }
        }
    }
    fclose(file);

    // Testausgabe:
    printf("Gelesenes Sudoku (n=%d, N=%d):\n", n, N);
    for (int row = 1; row <= N; row++) {
        for (int col = 1; col <= N; col++) {
            printf("%2d ", grid[row][col]);
        }
        printf("\n");
    }


    void *solver = ipasir_init();

    // Jede Zelle mindestens eine Zahl
    for(int r=1;r<=N;r++){
        for(int c=1;c<=N;c++){
            for (int k = 1; k <= N; k++){
                ipasir_add(solver, var(r, c, k, N));
            }
            ipasir_add(solver, 0);  // End of clause
        }
    }

    // Jede Zelle höchstens eine Zahl
    for (int r = 1; r <= N; r++) {
        for (int c = 1; c <= N; c++) {
            for (int k1 = 1; k1 <= N; k1++) {
                for (int k2 = k1 + 1; k2 <= N; k2++) {
                    ipasir_add(solver, -var(r, c, k1, N));
                    ipasir_add(solver, -var(r, c, k2, N));
                    ipasir_add(solver, 0);
                }
            }
        }
    }

    //ZEILE
    // Jede Zahl mindestens einmal pro Zeile
    for (int r = 1; r <= N; r++) {
        for (int k = 1; k <= N; k++) {
            for (int c = 1; c <= N; c++) {
                ipasir_add(solver, var(r, c, k, N));
            }
            ipasir_add(solver, 0);
        }
    }

    // Jede Zahl höchstens einmal pro Zeile
    for (int r = 1; r <= N; r++) {
        for (int k = 1; k <= N; k++) {
            for (int c1 = 1; c1 <= N; c1++) {
                for (int c2 = c1 + 1; c2 <= N; c2++) {
                    ipasir_add(solver, -var(r, c1, k, N));
                    ipasir_add(solver, -var(r, c2, k, N));
                    ipasir_add(solver, 0);
                }
            }
        }
    }

    // SPALTE
    // Jede Zahl mindestens einmal pro Spalte
    for (int c = 1; c <= N; c++) {
        for (int k = 1; k <= N; k++) {
            for (int r = 1; r <= N; r++) {
                ipasir_add(solver, var(r, c, k, N));
            }
            ipasir_add(solver, 0);
        }
    }

    // Jede Zahl höchstens einmal pro Spalte
    for (int c = 1; c <= N; c++) {
        for (int k = 1; k <= N; k++) {
            for (int r1 = 1; r1 <= N; r1++) {
                for (int r2 = r1 + 1; r2 <= N; r2++) {
                    ipasir_add(solver, -var(r1, c, k, N));
                    ipasir_add(solver, -var(r2, c, k, N));
                    ipasir_add(solver, 0);
                }
            }
        }
    }

    // BLOCK
    // Jede Zahl kommt genau einmal pro Block
    for (int br = 0; br < n; br++) {
        for (int bc = 0; bc < n; bc++) { 
            for (int k = 1; k <= N; k++) {
                // Mindestens einmal pro Block
                for (int dr = 1; dr <= n; dr++) {
                    for (int dc = 1; dc <= n; dc++) {
                        int r = br * n + dr;
                        int c = bc * n + dc;
                        ipasir_add(solver, var(r, c, k, N));
                    }
                }
                ipasir_add(solver, 0);

                // Höchstens einmal pro Block
                for (int dr1 = 1; dr1 <= n; dr1++) {
                    for (int dc1 = 1; dc1 <= n; dc1++) {
                        int r1 = br * n + dr1;
                        int c1 = bc * n + dc1;
                        for (int dr2 = dr1; dr2 <= n; dr2++) {
                            for (int dc2 = 1; dc2 <= n; dc2++) {
                                int r2 = br * n + dr2;
                                int c2 = bc * n + dc2;
                                if (r1 == r2 && c1 >= c2) continue;
                                ipasir_add(solver, -var(r1, c1, k, N));
                                ipasir_add(solver, -var(r2, c2, k, N));
                                ipasir_add(solver, 0);
                            }
                        }
                    }
                }
            }
        }
    }

    // Vorgegebene Zahlen (Sudoku-Eingabe)
    for (int r = 1; r <= N; r++) {
        for (int c = 1; c <= N; c++) {
            if (grid[r][c] > 0) {
                ipasir_add(solver, var(r, c, grid[r][c], N));
                ipasir_add(solver, 0);
            }
        }
    }


    printf("Löse Sudoku mit IPASIR...\n");
    int result = ipasir_solve(solver);

    if (result == 10) {
        printf("Sudoku-Lösung:\n");
        for (int r = 1; r <= N; r++) {
            for (int c = 1; c <= N; c++) {
                for (int k = 1; k <= N; k++) {
                    if (ipasir_val(solver, var(r, c, k, N)) > 0) {
                        printf("%2d ", k);
                        break;
                    }
                }
                if (c % n == 0) printf("| ");
            }
            printf("\n");
            if (r % n == 0) {
                for (int t = 0; t < N*7/2; t++) printf("-");
                printf("\n");
            }
        }
    } else {
        printf("Keine Lösung!\n");
    }

    ipasir_release(solver);

    return 0;
}
