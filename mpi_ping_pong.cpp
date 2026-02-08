#include<mpi.h>
#include<iostream>
#include<stdio.h>
using namespace std;

int main(int argc, char** argv){
    //Initialize teh MPI environment
    MPI_Init(&argc, &argv);

    //Get the number of processors
    int world_size;
    MPI_Comm_size(MPI_COMM_WORLD, &world_size);
    //Get the rank of the processor
    int world_rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);

    if(world_rank == 0){
        int ball = 10;

        MPI_Send(&ball,1, MPI_INT, 1, 0, MPI_COMM_WORLD);
        cout<<"Rank 0: I sent a messsage" << endl;
    }
    else if(world_rank==1){
        int my_mailbox;
        MPI_Status status;

        MPI_Recv(&my_mailbox,1,MPI_INT,0,0,MPI_COMM_WORLD,&status);
        cout<<"Rank 1: I received a message: " << my_mailbox << endl;
        my_mailbox++;

        MPI_Send(&my_mailbox, 1, MPI_INT, 0,0,MPI_COMM_WORLD);
        cout<< " Rank 1: I sent a new value (" <<my_mailbox<< ") back."<<endl;
    }

    MPI_Finalize();
    return 0;
}