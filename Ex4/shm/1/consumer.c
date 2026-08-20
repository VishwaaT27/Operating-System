#include <stdio.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
int main()
{
    key_t key;
    int shmid, i, len;
    char *str;
    key = ftok(".", 'A');
    shmid = shmget(key, 100, 0666);
    str = (char *)shmat(shmid, NULL, 0);
    printf("Consumer: String received = %s", str);
    len = strlen(str);
    if (str[len - 1] == '\n') len--;
    printf("Consumer: Reversed string = ");
    for (i = len - 1; i >= 0; i--) printf("%c", str[i]);
    printf("\n");
    shmdt(str);
    shmctl(shmid, IPC_RMID, NULL);
    return 0;
}