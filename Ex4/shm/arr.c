#include <stdio.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h>
#include <sys/wait.h>
struct Data
{
    int n;
    int a[100];
    int sum[4];
}; 
int main()
{
    key_t key = ftok(".", 'A');
    int shmid;
    struct Data *data;
    shmid = shmget(key, sizeof(struct Data), IPC_CREAT | 0666);
    data = (struct Data *)shmat(shmid, NULL, 0);
    printf("Enter n (multiple of 4): ");
    scanf("%d", &data->n);
    if (data->n % 4 != 0)
    {
        printf("n must be a multiple of 4\n");
        shmdt(data);
        shmctl(shmid, IPC_RMID, NULL);
        return 1;
    }
    printf("Enter %d elements:\n", data->n);
    for (int i = 0; i < data->n; i++) scanf("%d", &data->a[i]);
    int part = data->n / 4;
    data->sum[0] = 0;
    for (int i = 0; i < part; i++) data->sum[0] += data->a[i];
    printf("P1 Sum = %d\n", data->sum[0]);
    if (fork() == 0)
    {
        data->sum[1] = 0;
        for (int i = part; i < 2 * part; i++) data->sum[1] += data->a[i];
        printf("P2 Sum = %d\n", data->sum[1]);
        if (fork() == 0)
        {
            data->sum[2] = 0;
            for (int i = 2 * part; i < 3 * part; i++) data->sum[2] += data->a[i];
            printf("P3 Sum = %d\n", data->sum[2]);
            if (fork() == 0)
            {
                data->sum[3] = 0;
                for (int i = 3 * part; i < 4 * part; i++) data->sum[3] += data->a[i];
                printf("P4 Sum = %d\n", data->sum[3]);
                shmdt(data);
                return 0;
            }
            wait(NULL);
            shmdt(data);
            return 0;
        }
        wait(NULL);
        shmdt(data);
        return 0;
    }
    wait(NULL);
    printf("\nTotal Sum = %d\n",data->sum[0] +data->sum[1] +data->sum[2] +data->sum[3]);
    shmdt(data);
    shmctl(shmid, IPC_RMID, NULL);
    return 0;
}