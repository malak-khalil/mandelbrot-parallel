#include <stdio.h>
#include <mpi.h>
#include <stdlib.h>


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
    double AVG = 0;
    int N = 10; // number of trials
    double total_time[N];
    struct complex c;
    
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    

    int (*image)[WIDTH] = malloc(HEIGHT * sizeof(*image));
    int (*draft_image)[WIDTH] = malloc(HEIGHT * sizeof(*draft_image));

    for (int k=0; k<N; k++){

        for (int i = 0; i < HEIGHT; i++) {
            for (int j = 0; j < WIDTH; j++) {
                draft_image[i][j] = 0;
            }
        }


        MPI_Barrier(MPI_COMM_WORLD); //before recoring time we need to synchronize the processes 
        double start_time = MPI_Wtime();// Start measuring time

        int rows_assigned = rank;

        // Distribute work dynamically: each process asks for work as needed
        while (rows_assigned < HEIGHT) {
         
            for (int j = 0; j < WIDTH; j++) {
                c.real = (j - WIDTH / 2.0) * 4.0 / WIDTH;
                c.imag = (rows_assigned- HEIGHT / 2.0) * 4.0 / HEIGHT;
                draft_image[rows_assigned][j] = cal_pixel(c);
             }
             rows_assigned += size;
            }
            

        MPI_Reduce(draft_image, image, HEIGHT * WIDTH, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);


        double end_time = MPI_Wtime();// End measuring time

        //  root process prints the execution time
        if (rank == 0) {
            total_time[k] = ((double)(end_time - start_time));
            printf("Execution time of trial [%d]: %f seconds\n",k+1,total_time[k]);
            AVG += total_time[k];
        }
    
    }

    // Save the image only on the root process
    if (rank == 0) {
        save_pgm("dynamic.pgm", image);
        printf("The average execution time of 10 trials is: %f ms\n", AVG / N*1000);
    }

    free(image);
    free(draft_image);
    MPI_Finalize();
    return 0;
}