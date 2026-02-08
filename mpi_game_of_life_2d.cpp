#include <mpi.h>
#include <iostream>
#include <vector>
#include <cstdlib>
#include <unistd.h> // Needed for sleep()

using namespace std;

// === CONFIGURATION ===
#define DIM 3            // 3x3 Processors (Total 9)
#define SIZE 20          // Local grid size (Total grid will be 60x60)
// =====================

// This function checks if a Global (X, Y) coordinate is part of the Glider Gun pattern
// This hardcodes the shape from your image
bool is_glider_gun(int r, int c) {
    // Shift the pattern to start at row 2, col 2 so it doesn't hit the wall immediately
    int offset_r = 2; 
    int offset_c = 2;

    r -= offset_r;
    c -= offset_c;

    // Left Square
    if (r==5 && c==1) return true;
    if (r==5 && c==2) return true;
    if (r==6 && c==1) return true;
    if (r==6 && c==2) return true;

    // Left Guns
    if (r==5 && c==11) return true;
    if (r==6 && c==11) return true;
    if (r==7 && c==11) return true;
    if (r==4 && c==12) return true;
    if (r==8 && c==12) return true;
    if (r==3 && c==13) return true;
    if (r==9 && c==13) return true;
    if (r==3 && c==14) return true;
    if (r==9 && c==14) return true;
    if (r==6 && c==15) return true;
    if (r==4 && c==16) return true;
    if (r==8 && c==16) return true;
    if (r==5 && c==17) return true;
    if (r==6 && c==17) return true;
    if (r==7 && c==17) return true;
    if (r==6 && c==18) return true;

    // Right Guns
    if (r==3 && c==21) return true;
    if (r==4 && c==21) return true;
    if (r==5 && c==21) return true;
    if (r==3 && c==22) return true;
    if (r==4 && c==22) return true;
    if (r==5 && c==22) return true;
    if (r==2 && c==23) return true;
    if (r==6 && c==23) return true;
    if (r==1 && c==25) return true;
    if (r==2 && c==25) return true;
    if (r==6 && c==25) return true;
    if (r==7 && c==25) return true;

    // Right Square
    if (r==3 && c==35) return true;
    if (r==4 && c==35) return true;
    if (r==3 && c==36) return true;
    if (r==4 && c==36) return true;

    return false;
}

// Counts neighbors and decides if cell lives or dies
void update(vector<int>& old_g, vector<int>& new_g, int full_width) {
    for (int r = 1; r <= SIZE; r++) {
        for (int c = 1; c <= SIZE; c++) {
            int idx = r * full_width + c;
            int count = 0;
            
            count += old_g[(r - 1) * full_width + (c - 1)]; 
            count += old_g[(r - 1) * full_width + c];       
            count += old_g[(r - 1) * full_width + (c + 1)]; 
            count += old_g[r * full_width + (c - 1)];       
            count += old_g[r * full_width + (c + 1)];       
            count += old_g[(r + 1) * full_width + (c - 1)]; 
            count += old_g[(r + 1) * full_width + c];       
            count += old_g[(r + 1) * full_width + (c + 1)]; 

            if (old_g[idx] == 1) {
                if (count == 2 || count == 3) new_g[idx] = 1;
                else new_g[idx] = 0;
            } else {
                if (count == 3) new_g[idx] = 1;
                else new_g[idx] = 0;
            }
        }
    }
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, num_procs;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &num_procs);

    // Verify correct number of processors
    if (num_procs != DIM * DIM) {
        if (rank == 0) cout << "Error: Run with -n " << DIM * DIM << endl;
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    // --- 1. SETUP ---
    int row_pos = rank / DIM;
    int col_pos = rank % DIM;

    // Neighbors
    int up = (row_pos == 0) ? MPI_PROC_NULL : (row_pos - 1) * DIM + col_pos;
    int down = (row_pos == DIM - 1) ? MPI_PROC_NULL : (row_pos + 1) * DIM + col_pos;
    int left  = (col_pos == 0) ? MPI_PROC_NULL : row_pos * DIM + (col_pos - 1);
    int right  = (col_pos == DIM - 1) ? MPI_PROC_NULL : row_pos * DIM + (col_pos + 1);

    int width = SIZE + 2; // Width including ghost cells
    int area = width * width;

    vector<int> grid(area, 0);
    vector<int> next_grid(area, 0);

    // Buffers for communication
    vector<int> s_left(SIZE), r_left(SIZE);
    vector<int> s_right(SIZE), r_right(SIZE);
    MPI_Request reqs[4];

    // --- 2. INITIALIZE PATTERN ---
    // Every rank calculates which part of the "Global" pattern belongs to it
    for (int r = 1; r <= SIZE; r++) {
        for (int c = 1; c <= SIZE; c++) {
            // Calculate Global Coordinates
            int global_r = (row_pos * SIZE) + r;
            int global_c = (col_pos * SIZE) + c;

            if (is_glider_gun(global_r, global_c)) {
                grid[r * width + c] = 1;
            } else {
                grid[r * width + c] = 0;
            }
        }
    }

    // Prepare buffer for visualization (Rank 0 will need big memory)
    vector<int> local_real_data(SIZE * SIZE);
    vector<int> all_data;
    if (rank == 0) {
        all_data.resize(SIZE * SIZE * num_procs);
    }

    // --- 3. SIMULATION LOOP ---
    for (int step = 0; step < 200; step++) { // Run for 200 steps

        // === VISUALIZATION SECTION ===
        // 1. Copy only real data (no ghosts) to a buffer
        int idx = 0;
        for (int r = 1; r <= SIZE; r++) {
            for (int c = 1; c <= SIZE; c++) {
                local_real_data[idx++] = grid[r * width + c];
            }
        }

        // 2. Gather everyone's data to Rank 0
        MPI_Gather(local_real_data.data(), SIZE * SIZE, MPI_INT, 
                   all_data.data(), SIZE * SIZE, MPI_INT, 
                   0, MPI_COMM_WORLD);

        // 3. Rank 0 Prints the "Movie"
        if (rank == 0) {
            system("clear"); // Clear terminal screen
            cout << "Step: " << step << " (Press Ctrl+C to Stop)" << endl;

            // Reconstruct the 2D Global Grid from the 1D gathered data
            // We have to figure out which block belongs to which rank
            vector<vector<char>> display(DIM * SIZE, vector<char>(DIM * SIZE, ' '));

            for (int p = 0; p < num_procs; p++) {
                int p_row = p / DIM;
                int p_col = p % DIM;
                
                for (int r = 0; r < SIZE; r++) {
                    for (int c = 0; c < SIZE; c++) {
                        int val = all_data[p * (SIZE * SIZE) + (r * SIZE) + c];
                        int final_r = p_row * SIZE + r;
                        int final_c = p_col * SIZE + c;
                        
                        if (val == 1) display[final_r][final_c] = 'O'; // Alive
                        else display[final_r][final_c] = '.';          // Dead
                    }
                }
            }

            // Print the final assembled picture
            for (int r = 0; r < DIM * SIZE; r++) {
                for (int c = 0; c < DIM * SIZE; c++) {
                    cout << display[r][c] << " ";
                }
                cout << endl;
            }
            
            usleep(100000); // Wait 0.1 seconds so eyes can track movement
        }

        // === COMMUNICATION SECTION (GHOST CELLS) ===

        // 1. Send Left/Right
        for (int k = 0; k < SIZE; k++) {
            s_left[k] = grid[(k + 1) * width + 1];         
            s_right[k] = grid[(k + 1) * width + SIZE];     
        }

        MPI_Isend(&s_right[0], SIZE, MPI_INT, right, 0, MPI_COMM_WORLD, &reqs[0]);
        MPI_Irecv(&r_right[0], SIZE, MPI_INT, right, 1, MPI_COMM_WORLD, &reqs[1]);
        MPI_Isend(&s_left[0], SIZE, MPI_INT, left, 1, MPI_COMM_WORLD, &reqs[2]);
        MPI_Irecv(&r_left[0], SIZE, MPI_INT, left, 0, MPI_COMM_WORLD, &reqs[3]);

        MPI_Waitall(4, reqs, MPI_STATUSES_IGNORE);

        for (int k = 0; k < SIZE; k++) {
            grid[(k + 1) * width + (SIZE + 1)] = r_right[k]; 
            grid[(k + 1) * width + 0] = r_left[k];           
        }

        // 2. Send Up/Down (Full Width)
        MPI_Isend(&grid[1 * width], width, MPI_INT, up, 2, MPI_COMM_WORLD, &reqs[0]);
        MPI_Irecv(&grid[0], width, MPI_INT, up, 3, MPI_COMM_WORLD, &reqs[1]);
        
        MPI_Isend(&grid[SIZE * width], width, MPI_INT, down, 3, MPI_COMM_WORLD, &reqs[2]);
        MPI_Irecv(&grid[(SIZE + 1) * width], width, MPI_INT, down, 2, MPI_COMM_WORLD, &reqs[3]);

        MPI_Waitall(4, reqs, MPI_STATUSES_IGNORE);

        // === UPDATE SECTION ===
        update(grid, next_grid, width);
        grid.swap(next_grid);
    }

    MPI_Finalize();
    return 0;
}