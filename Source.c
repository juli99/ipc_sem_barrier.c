#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <unistd.h>
#include <sys/wait.h>

#define MAX_PROCESSES 500

union semun {
    int val;
};

struct sembuf op;

void sem_op(int semid, int sem_num, int val) {
    op.sem_num = sem_num;
    op.sem_op = val;
    op.sem_flg = 0;
    if (semop(semid, &op, 1) == -1) {
        perror("semop");
        exit(1);
    }
}

int main(int argc, char *argv[]) {

    if (argc != 3) {
        fprintf(stderr, "usage: %s <max_num> <processes>\n", argv[0]);
        return 1;
    }

    int max_num = atoi(argv[1]);
    int n = atoi(argv[2]);

    if (n <= 0 || n > MAX_PROCESSES) {
        fprintf(stderr, "num processes must be between 1 and %d\n", MAX_PROCESSES);
        return 1;
    }
    if (max_num < 0) {
        fprintf(stderr, "max number cant be negative\n");
        return 1;
    }

    int semid = semget(IPC_PRIVATE, n, IPC_CREAT | 0600);
    if (semid == -1) {
        perror("semget");
        exit(1);
    }


    union semun arg;
    for (int i = 0; i < n; i++) {
        arg.val = n - 1 - i;
        semctl(semid, i, SETVAL, arg);
    }

    for (int i = 0; i < n; i++) {
        pid_t pid = fork();

        if (pid < 0) {
            perror("fork");
            exit(1);
        }

        if (pid == 0) {
            for (int num = i + 1; num <= max_num; num += n) {
            
                sem_op(semid, i, -(n-1));
                printf("%d\n", num);
                fflush(stdout);
                
                for (int j = 0; j < n; j++) {
                    if (j != i)
                        sem_op(semid, j, 1);
                }
            }
            exit(0);
        }
    }

    for (int i = 0; i < n; i++)
        wait(NULL);

    semctl(semid, 0, IPC_RMID);
    return 0;
}
