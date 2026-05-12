#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <unistd.h>
#include <sys/wait.h>

#define NUM_PROCESSES 5
#define MAX_NUMBER 100


void sem_op(int semid, int sem_num, int op_val) {
    struct sembuf op;
    op.sem_num = sem_num;
    op.sem_op = op_val;
    op.sem_flg = 0;
    if (semop(semid, &op, 1) == -1) {
        perror("semop failed");
        exit(1);
    }
}

int main() {
    
    int semid = semget(IPC_PRIVATE, NUM_PROCESSES, IPC_CREAT | 0666);
    if (semid == -1) {
        perror("semget failed");
        exit(1);
    }

    
    for (int i = 0; i < NUM_PROCESSES; i++) {
        if (semctl(semid, i, SETVAL, 4 - i) == -1) {
            perror("semctl failed");
            exit(1);
        }
    }

    
    for (int i = 0; i < NUM_PROCESSES; i++) {
        pid_t pid = fork();
        if (pid == 0) {
         
            for (int num = i + 1; num <= MAX_NUMBER; num += NUM_PROCESSES) {
                sem_op(semid, i, -4);
                printf("Process %d: %d\n", i, num);
                fflush(stdout);

                
                for (int j = 0; j < NUM_PROCESSES; j++) {
                    if (j != i) {
                        sem_op(semid, j, +1);
                    }
                }
            }
            exit(0); 
        }
        else if (pid < 0) {
            perror("fork failed");
            exit(1);
        }
    }


    for (int i = 0; i < NUM_PROCESSES; i++) {
        wait(NULL);
    }

    
   