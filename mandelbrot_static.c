#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#define WIDTH 640
#define HEIGHT 480
#define MAX_ITER 255

struct complex{
  double real;
  double imag;
};


int cal_pixel(struct complex c) {
    

            double z_real = 0;
            double z_imag = 0;

            double z_real2, z_imag2, lengthsq;

            int iter = 0;
            do {
                z_real2 = z_real * z_real;
                z_imag2 = z_imag * z_imag;

                z_imag = 2 * z_real * z_imag + c.imag;
                z_real = z_real2 - z_imag2 + c.real;
                lengthsq =  z_real2 + z_imag2;
                iter++;
            }
            while ((iter < MAX_ITER) && (lengthsq < 4.0));

            return iter;

}

void save_pgm(const char *filename, int image[HEIGHT][WIDTH]) {
    FILE* pgmimg; 
    int temp;
    pgmimg = fopen(filename, "wb"); 
    fprintf(pgmimg, "P2\n"); // Writing Magic Number to the File   
    fprintf(pgmimg, "%d %d\n", WIDTH, HEIGHT);  // Writing Width and Height
    fprintf(pgmimg, "255\n");  // Writing the maximum gray value 
    int count = 0; 
    
    for (int i = 0; i < HEIGHT; i++) { 
        for (int j = 0; j < WIDTH; j++) { 
            temp = image[i][j]; 
            fprintf(pgmimg, "%d ", temp); // Writing the gray values in the 2D array to the file 
        } 
        fprintf(pgmimg, "\n"); 
    } 
    fclose(pgmimg); 
} 

int main(int argc, char *argv[]) {
    int rank, size;
    int image[HEIGHT][WIDTH];
    double AVG = 0;
    int N = 10; // number of trials
    double total_time[N];
    struct complex c;
    
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    
    for (int k=0; k<N; k++){
        MPI_Barrier(MPI_COMM_WORLD); 
      double start_time = MPI_Wtime(); // Start measuring time
      
        // here we will divide the work statistically which means each process will compute a portion of the rows
        int rows_per_process = HEIGHT / size;
        int start_row = rank * rows_per_process;
        int end_row = (rank == size - 1) ? HEIGHT : start_row + rows_per_process;
        
        for (int i = start_row; i < end_row; i++) {
            for (int j = 0; j < WIDTH; j++) {
                c.real = (j - WIDTH / 2.0) * 4.0 / WIDTH;
                c.imag = (i - HEIGHT / 2.0) * 4.0 / HEIGHT;
                image[i][j] = cal_pixel(c);
            }
        }
    // USE MPI TO Send the calculated rows to the root process
        if (rank != 0) {
            MPI_Send(&image[start_row][0], (end_row-start_row)*WIDTH, MPI_INT, 0, 0, MPI_COMM_WORLD);
        } else {
            for (int worker = 1; worker< size; worker++) {
                int worker_row = worker * rows_per_process;
                int worker_end_row = (worker == size - 1) ? HEIGHT : worker_row + rows_per_process;
                MPI_Recv(&image[worker_row][0], (worker_end_row - worker_row) * WIDTH, MPI_INT, worker, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            }
        }
        double end_time = MPI_Wtime();// End measuring time
    if (rank == 0){  
        total_time[k] = ((double)(end_time - start_time));
        printf("Execution time of trial [%d]: %f seconds\n", k + 1, total_time[k]);
        AVG += total_time[k];
    }
    }
    // Save the image only on the root process
    if (rank == 0) {
        save_pgm("static.pgm", image);
        printf("The average execution time of 10 trials is: %f ms\n",AVG / N * 1000);
    }

    MPI_Finalize();
    return 0;
}