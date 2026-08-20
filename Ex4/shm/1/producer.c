#include <stdio.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
int main()
{
    key_t key;
    int shmid;
    char *str;
    key = ftok(".", 'A');
    shmid = shmget(key, 100, IPC_CREAT | 0666);
    str = (char *)shmat(shmid, NULL, 0);
    printf("Producer: Enter a string: ");
    fgets(str, 100, stdin);
    printf("Producer: String stored in shared memory.\n");
    shmdt(str);
    return 0;
}