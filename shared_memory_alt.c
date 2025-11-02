/* Автор: Сокун Михаил
   Группа: КВБО-07-23
   Назначение: взаимодействие процессов через разделяемую память System V
   Файл: shared_memory_alt.c
*/

#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>

#define SHM_KEY 4040
#define SHM_SIZE 256

int main(void) {
    int shmid;
    char *shared_data;

    shmid = shmget(SHM_KEY, SHM_SIZE, IPC_CREAT | 0666);
    if (shmid < 0) {
        perror("shmget");
        exit(EXIT_FAILURE);
    }

    pid_t pid = fork();

    if (pid == 0) {
        // Дочерний процесс
        sleep(1);
        shared_data = (char *)shmat(shmid, NULL, 0);
        if (shared_data == (char *)-1) {
            perror("shmat");
            exit(EXIT_FAILURE);
        }

        printf("[child] Прочитано из памяти: %s\n", shared_data);
        shmdt(shared_data);
        exit(0);
    } else {
        // Родительский процесс
        shared_data = (char *)shmat(shmid, NULL, 0);
        if (shared_data == (char *)-1) {
            perror("shmat");
            exit(EXIT_FAILURE);
        }

        strcpy(shared_data, "Привет от родителя через разделяемую память!");
        printf("[parent] Сообщение записано в общую память.\n");

        shmdt(shared_data);
        wait(NULL);
        shmctl(shmid, IPC_RMID, NULL);
        printf("[parent] Общая память освобождена.\n");
    }

    return 0;
}
