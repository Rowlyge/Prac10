/* Автор: Сокун Михаил
   Назначение: демонстрация работы с разделяемой памятью
   и семафорами для обеспечения взаимного исключения
   Файл: shared_memory_sem.c
*/

#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <unistd.h>
#include <string.h>

#define SHM_KEY 1234
#define SEM_KEY 5678
#define SHM_SIZE 256

// Структура для обмена сообщениями
struct shm_data {
    char message[SHM_SIZE];
};

union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

// Функции для управления семафором
void sem_lock(int semid) {
    struct sembuf sb = {0, -1, 0};
    semop(semid, &sb, 1);
}

void sem_unlock(int semid) {
    struct sembuf sb = {0, 1, 0};
    semop(semid, &sb, 1);
}

int main() {
    int shmid, semid;
    struct shm_data *data;
    pid_t pid;

    // Создание разделяемой памяти
    shmid = shmget(SHM_KEY, sizeof(struct shm_data), IPC_CREAT | 0666);
    if (shmid < 0) {
        perror("shmget");
        exit(1);
    }

    // Присоединяем память
    data = (struct shm_data *)shmat(shmid, NULL, 0);
    if (data == (struct shm_data *)-1) {
        perror("shmat");
        exit(1);
    }

    // Создание семафора
    semid = semget(SEM_KEY, 1, IPC_CREAT | 0666);
    if (semid < 0) {
        perror("semget");
        exit(1);
    }

    union semun arg;
    arg.val = 1; // инициализация семафора (доступ открыт)
    semctl(semid, 0, SETVAL, arg);

    pid = fork();

    if (pid == 0) {
        // Дочерний процесс
        sleep(1); // ждём, пока родитель запишет сообщение
        sem_lock(semid);
        printf("[child] Читает сообщение: %s\n", data->message);
        sem_unlock(semid);
    } else {
        // Родительский процесс
        sem_lock(semid);
        strcpy(data->message, "Привет от родителя через семафор и shared memory!");
        printf("[parent] Сообщение записано в память.\n");
        sem_unlock(semid);

        sleep(2); // ждём завершения дочернего
        // Очистка
        shmdt(data);
        shmctl(shmid, IPC_RMID, NULL);
        semctl(semid, 0, IPC_RMID);
        printf("[parent] Общая память и семафор освобождены.\n");
    }

    return 0;
}

