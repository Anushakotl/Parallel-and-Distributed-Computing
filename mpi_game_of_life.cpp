#include <mpi.h>
#include <iostream>
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h> // For Sleep() and system()

using namespace std;

#define WIDTH 20         // Made grid wider for better visuals
#define GLOBAL_HEIGHT 20 // Made grid taller

int main(int argc, char** argv) {
    // Clear screen once at start to give us a clean slate
    system("cls");

    // 1. INITIALIZE MPI
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // 2. MEMORY SETUP
    int local_rows = GLOBAL_HEIGHT / size;
    int total_elements = (local_rows + 2) * WIDTH; // +2 for Ghost Rows
    
    vector<int> grid(total_elements, 0);
    
    // Seed random number generator uniquely for each rank
    srand(time(NULL) + rank * 100);

    // Initialize Real Rows (1 to local_rows)
    for (int r = 1; r <= local_rows; r++) {
        for (int c = 0; c < WIDTH; c++) {
            // 30% chance of being alive (creates better patterns than 50%)
            grid[r * WIDTH + c] = (rand() % 100 < 30) ? 1 : 0; 
        }
    }

    int top_neighbor = (rank == 0) ? size - 1 : rank - 1;
    int bottom_neighbor = (rank == size - 1) ? 0 : rank + 1;

    // --- TIME LOOP (Animation) ---
    // Runs for 100 frames
    for (int step = 0; step < 100; step++) {

        // --- PART A: GHOST CELL EXCHANGE (COMMUNICATION) ---
        MPI_Request reqs[4];
        MPI_Status stats[4];

        // Send UP / Recv UP
        MPI_Isend(&grid[1 * WIDTH], WIDTH, MPI_INT, top_neighbor, 0, MPI_COMM_WORLD, &reqs[0]);
        MPI_Irecv(&grid[0], WIDTH, MPI_INT, top_neighbor, 0, MPI_COMM_WORLD, &reqs[1]);
        
        // Send DOWN / Recv DOWN
        MPI_Isend(&grid[local_rows * WIDTH], WIDTH, MPI_INT, bottom_neighbor, 1, MPI_COMM_WORLD, &reqs[2]);
        MPI_Irecv(&grid[(local_rows + 1) * WIDTH], WIDTH, MPI_INT, bottom_neighbor, 1, MPI_COMM_WORLD, &reqs[3]);

        // Wait for all mail to arrive
        MPI_Waitall(4, reqs, stats);

        // --- PART B: COMPUTE RULES (LOGIC) ---
        vector<int> next_grid(total_elements, 0);

        for (int r = 1; r <= local_rows; r++) {
            for (int c = 0; c < WIDTH; c++) {
                
                int alive_neighbors = 0;
                
                // Check 8 neighbors
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        if (dy == 0 && dx == 0) continue; // Skip self

                        int nr = r + dy;
                        int nc = c + dx;

                        // Wrap Columns (Left/Right)
                        if (nc < 0) nc = WIDTH - 1;
                        else if (nc >= WIDTH) nc = 0;

                        // Note: Ghost rows handle vertical wrapping automatically!
                        if (grid[nr * WIDTH + nc] == 1) alive_neighbors++;
                    }
                }

                // Apply Game of Life Rules
                int current_cell = grid[r * WIDTH + c];
                int next_state = 0;

                if (current_cell == 1) {
                    if (alive_neighbors == 2 || alive_neighbors == 3) next_state = 1;
                } else {
                    if (alive_neighbors == 3) next_state = 1;
                }
                
                next_grid[r * WIDTH + c] = next_state;
            }
        }

        // Update Grid
        grid = next_grid;

        // --- PART C: VISUALIZATION ---
        // Only Rank 0 prints. We use a barrier so ranks stay synchronized.
        MPI_Barrier(MPI_COMM_WORLD);

        if (rank == 0) {
            // Magic Code: Moves cursor to Top-Left (0,0) without clearing.
            // This prevents the flickering effect.
            printf("\033[H"); 
            printf("--- Generation %d ---\n", step + 1);
            
            for (int r = 1; r <= local_rows; r++) {
                for (int c = 0; c < WIDTH; c++) {
                    // Use "##" for Alive (looks like a pixel) and "  " for Dead
                    if (grid[r * WIDTH + c] == 1) printf("##");
                    else printf("  ");
                }
                printf("\n");
            }
            // Sleep for 150ms to create animation speed
            Sleep(150); 
        }
    }

    MPI_Finalize();
    return 0;
}
